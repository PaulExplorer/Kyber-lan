// Copyright Armchair Developers / Sean Kahler. Licensed under GPLv3.

#define _WINSOCKAPI_
// Copyright Armchair Developers / Sean Kahler. Licensed under GPLv3.

#include <RPC/Interface/Common.h>

#include <Base/Log.h>
#include <Core/Program.h>
#include <grpcpp/support/status.h>

#include <FastDelegate.h>
#include <mutex>

namespace Kyber
{
using grpc::Status;
using grpc::StatusCode;

using namespace kyber_interface;

ServerUnaryReactor* CommonInterfaceService::GetInfo(
    CallbackServerContext* context, const kyber_common::Empty* request, kyber_interface::CommonState* response)
{
    ServerUnaryReactor* reactor = context->DefaultReactor();

    if (g_program == nullptr)
    {
        reactor->Finish(Status::OK);
        return reactor;
    }

    if (g_program->m_server != nullptr)
    {
        const ServerInfoSnapshot snapshot = g_program->m_server->GetInfoSnapshot();
        if (snapshot.running)
        {
            kyber_interface::ServerState* server = response->mutable_server();
            server->set_id(snapshot.id);
            server->mutable_levelsetup()->set_map(snapshot.level);
            server->mutable_levelsetup()->set_mode(snapshot.mode);
            server->set_maprotationindex(snapshot.mapRotationIndex);

            for (const ServerPlayerSnapshot& player : snapshot.players)
            {
                kyber_common::ServerPlayer* protoPlayer = server->add_playerlist();
                protoPlayer->set_id(std::to_string(player.id));
                protoPlayer->set_name(player.name);
                protoPlayer->set_teamid(player.teamId);
            }
        }
        else if (g_program->m_client != nullptr && g_program->m_client->m_connected)
        {
            response->mutable_client()->set_serverid(g_program->m_server->m_socketSpawnInfo.serverName);
        }
    }

    bool vivoxInitialized = g_program->m_client != nullptr && g_program->m_client->m_voipManager != nullptr &&
                            !g_program->m_client->m_voipManager->GetRenderDevices().empty();
    response->set_vivoxinitialized(vivoxInitialized);

    reactor->Finish(Status::OK);
    return reactor;
}

ServerUnaryReactor* CommonInterfaceService::RunCommand(
    CallbackServerContext* context, const kyber_interface::RunCommandRequest* request, kyber_common::Empty* response)
{
    ServerUnaryReactor* reactor = context->DefaultReactor();

    if (g_program == nullptr || g_program->m_console == nullptr)
    {
        KYBER_LOG(Warning, "[Console] Ignoring RunCommand before console is initialized: " << request->command());
        reactor->Finish(Status(StatusCode::UNAVAILABLE, "Console is not initialized yet"));
        return reactor;
    }

    auto delegate = fastdelegate::FastDelegate<void(const char*)>([](const char* result) {
        if (result == nullptr || strlen(result) == 0)
        {
            return;
        }

        KYBER_LOG(Info, "[Console] Result: " << result);
    });
    Console_enqueueCommand(request->command().c_str(), delegate);

    reactor->Finish(Status::OK);
    return reactor;
}

} // namespace Kyber
