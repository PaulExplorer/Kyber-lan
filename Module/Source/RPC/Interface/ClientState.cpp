// Copyright Armchair Developers / Sean Kahler. Licensed under GPLv3.

#define _WINSOCKAPI_
#include <RPC/Interface/ClientState.h>

#include <Base/Log.h>
#include <Core/Program.h>
#include <Core/ThreadExecutor.h>
#include <Utilities/StringUtils.h>

#include <grpcpp/support/status.h>

namespace Kyber
{
using grpc::Status;

using namespace kyber_interface;

ServerUnaryReactor* ClientInterfaceService::JoinServer( 
    CallbackServerContext* context, const JoinServerRequest* request, kyber_common::Empty* response)
{
    const std::string id = request->id();
    const std::string ip = request->ip();
    const uint16_t port = static_cast<uint16_t>(request->port());
    const bool spectate = request->spectate();
    const bool proxied = request->type() == kyber_interface::JoinServerType::PROXIED;
    const std::string joinToken = request->jointoken();

    ServerUnaryReactor* reactor = context->DefaultReactor();
    if (g_threadExecutor == nullptr)
    {
        reactor->Finish(Status(grpc::StatusCode::UNAVAILABLE, "Thread executor is not initialized"));
        return reactor;
    }

    g_threadExecutor->Queue(GameThread_Client, [id, ip, port, spectate, proxied, joinToken]() {
        if (g_program == nullptr || g_program->m_client == nullptr)
        {
            return;
        }
        g_program->m_client->m_joinToken = joinToken;
        g_program->m_client->JoinServer(id, ip, port, spectate, proxied, true);
    });

    reactor->Finish(Status::OK);
    return reactor;
}

ServerUnaryReactor* ClientInterfaceService::SetVoipSettings(CallbackServerContext* context,
    const kyber_interface::SetVoipSettingsRequest* request, kyber_common::Empty* response)
{
    KYBER_LOG(Info, "[RPC] Setting VoIP settings");

    VoipManager* voipManager = g_program->m_client->m_voipManager;
    if (!voipManager)
    {
        KYBER_LOG(Warning, "[RPC] VoIP manager not initialized");
        ServerUnaryReactor* reactor = context->DefaultReactor();
        reactor->Finish(Status::OK);
        return reactor;
    }
    
    voipManager->SetEnabled(request->enabled());

    voipManager->SetCaptureDevice(request->inputdeviceid());
    voipManager->SetRenderDevice(request->outputdeviceid());
    voipManager->SetInputVolume(request->inputvolume());
    voipManager->SetSpeakerVolume(request->outputvolume());

    voipManager->SetPushToTalkEnabled(request->pushtotalkenabled());
    if (request->pushtotalkenabled() && request->has_pushtotalkkey())
    {
        voipManager->SetPushToTalkKey(request->pushtotalkkey());
    }

    if (request->enabled())
    {
        g_program->m_client->AttemptJoinVoip();
    }
    else
    {
        voipManager->RemoveSession();
    }

    ServerUnaryReactor* reactor = context->DefaultReactor();
    reactor->Finish(Status::OK);
    return reactor;
}

ServerUnaryReactor* ClientInterfaceService::GetVoipSettings(CallbackServerContext* context,
    const kyber_common::Empty* request, kyber_interface::VoipSettings* response)
{
    VoipManager* voipManager = g_program->m_client->m_voipManager;
    if (!voipManager)
    {
        KYBER_LOG(Warning, "VoIP manager not initialized");
        ServerUnaryReactor* reactor = context->DefaultReactor();
        reactor->Finish(Status::OK);
        return reactor;
    }

    for (const auto& device : voipManager->GetCaptureDevices())
    {
        auto out = response->add_inputdevices();
        out->set_id(device.identifier);
        out->set_name(device.displayName);
    }

    for (const auto& device : voipManager->GetRenderDevices())
    {
        auto out = response->add_outputdevices();
        out->set_id(device.identifier);
        out->set_name(device.displayName);
    }

    ServerUnaryReactor* reactor = context->DefaultReactor();
    reactor->Finish(Status::OK);
    return reactor;
}
} // namespace Kyber
