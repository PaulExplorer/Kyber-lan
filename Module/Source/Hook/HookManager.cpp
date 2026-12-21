// Copyright Armchair Developers / Sean Kahler. Licensed under GPLv3.
// Adapted from ReShade.

#include <Hook/HookManager.h>
#include <Utilities/ErrorUtils.h>
#include <Utilities/PlatformUtils.h>

#include <algorithm>
#include <cassert>
#include <vector>
#include <mutex>

namespace Kyber
{
std::vector<Hook> hooks;
std::mutex hooksMutex;

enum class HookMethod
{
    export_hook,
    function_hook,
    vtable_hook
};
struct NamedHook : public Hook
{
    const char* name;
    HookMethod method;
};
void HookManager::CreateHook(Hook::Address target, LPVOID replacement)
{
    // Held across install + registration: a game thread entering the
    // replacement function calls HookManager::Call(), which takes the same
    // lock while searching, so it can never observe a half-registered hook
    // and cache a null trampoline in its static.
    const std::lock_guard<std::mutex> lock(hooksMutex);

    // The ModLoader is reconstructed on every level load and re-registers
    // its hooks each time. Installing a second safetyhook on an already
    // hooked target corrupts the first hook's trampoline (the underlying
    // allocation is freed/reused), which crashes the next level transition
    // when the hook calls through it. Keep the first installation.
    const bool alreadyHooked = std::find_if(hooks.cbegin(), hooks.cend(), [target, replacement](const Hook& hook) {
                                   return hook.target == target && hook.replacement == replacement &&
                                          hook.trampoline != nullptr && hook.trampoline != hook.target;
                               }) != hooks.cend();
    if (alreadyHooked)
    {
        return;
    }

    Hook hook;
    hook.target = target;
    hook.trampoline = target;
    hook.replacement = replacement;
    hook.install();
    hooks.push_back(std::move(hook));
}
void HookManager::EnableHook(Hook::Address target)
{
    const std::lock_guard<std::mutex> lock(hooksMutex);
    for (auto& hook : hooks)
    {
        if (hook.target == target)
        {
            hook.install();
            return;
        }
    }
}
void HookManager::DisableHook(Hook::Address target)
{
    const std::lock_guard<std::mutex> lock(hooksMutex);
    for (auto& hook : hooks)
    {
        if (hook.target == target)
        {
            hook.uninstall();
            return;
        }
    }
}
void HookManager::RemoveHook(Hook::Address target)
{
    const std::lock_guard<std::mutex> lock(hooksMutex);
    for (auto it = hooks.begin(); it != hooks.end(); ++it)
    {
        if (it->target == target)
        {
            it->uninstall();
            hooks.erase(it);
            return;
        }
    }
}
void HookManager::RemoveHooks()
{
    const std::lock_guard<std::mutex> lock(hooksMutex);
    for (auto& hook : hooks)
    {
        hook.uninstall();
    }
    hooks.clear();
}
Hook::Address HookManager::Call(LPVOID replacement, Hook::Address target)
{
    assert(target != nullptr || replacement != nullptr);

    for (int attempt = 0; attempt < 2; ++attempt)
    {
        // Protect access to hook list with a mutex
        const std::lock_guard<std::mutex> lock(hooksMutex);

        // Enumerate list of installed hooks and find matching one
        const auto it = std::find_if(hooks.cbegin(), hooks.cend(), [target, replacement](const Hook& hook) {
            // If only a target Address is provided, find the matching hook
            if (replacement == nullptr)
                return hook.target == target;
            // Otherwise search with the replacement function Address (since the target Address may not be known inside
            // a replacement function)
            return hook.replacement == replacement &&
                   // Optionally compare the target Address too, in case the replacement function is used to hook
                   // multiple targets (do not do this if it is unknown)
                   (target == nullptr || hook.target == target);
        });

        if (it != hooks.cend() && it->valid() && it->trampoline != nullptr && it->trampoline != it->target)
        {
            return it->Call();
        }
    }

    return nullptr;
}
} // namespace Kyber