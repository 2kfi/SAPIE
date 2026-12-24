/* Copyright (C) 2019 Mr Goldberg
   This file is part of the Goldberg Emulator

   The Goldberg Emulator is free software; you can redistribute it and/or
   modify it under the terms of the GNU Lesser General Public
   License as published by the Free Software Foundation; either
   version 3 of the License, or (at your option) any later version.

   The Goldberg Emulator is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with the Goldberg Emulator; if not, see
   <http://www.gnu.org/licenses/>.  */

#include "steam_client.h"
#include "steam_client_legacy.h"
#include "steam_user_legacy.h"
#include "steam_gameserver_legacy.h"
#include "steam_friends_legacy.h"
#include "steam_userstats_legacy.h"
#include "steam_utils_legacy.h"
#include "steam_matchmaking_servers_legacy.h"
#include "steam_apps_legacy.h"
#include "steam_remoteplay_legacy.h"
#include "steam_timeline_legacy.h"
#include "steam_networkingsockets_legacy.h"
#include "steam_ugc_legacy.h"

#include "settings_parser.h"
#include "interface_version.h"

static std::mutex kill_background_thread_mutex;
static std::condition_variable kill_background_thread_cv;
static bool kill_background_thread;
static void background_thread(Steam_Client *client)
{
    PRINT_DEBUG("background thread starting\n");

    while (1) {
        {
            std::unique_lock<std::mutex> lck(kill_background_thread_mutex);
            if (kill_background_thread || kill_background_thread_cv.wait_for(lck, std::chrono::seconds(1)) != std::cv_status::timeout) {
                if (kill_background_thread) {
                    PRINT_DEBUG("background thread exit\n");
                    return;
                }
            }
        }

        unsigned long long time = std::chrono::duration_cast<std::chrono::duration<unsigned long long>>(std::chrono::system_clock::now().time_since_epoch()).count();

        if (time > client->last_cb_run + 1) {
            global_mutex.lock();
            PRINT_DEBUG("background thread run\n");
            client->network->Run();
            client->run_every_runcb->run();
            global_mutex.unlock();
        }
    }
}

Steam_Client::Steam_Client()
{
    uint32 appid = create_localstorage_settings(&settings_client, &settings_server, &local_storage);

    callback_results_client = new SteamCallResults();
    callback_results_server = new SteamCallResults();
    callbacks_client = new SteamCallBacks(callback_results_client);
    callbacks_server = new SteamCallBacks(callback_results_server);
    run_every_runcb = new RunEveryRunCB();

    network = new Networking(settings_server->get_local_steam_id(), appid, settings_server->get_port(), &(settings_server->custom_broadcasts), settings_server->disable_networking, callbacks_client);

    PRINT_DEBUG("steam client init: id: %llu server id: %llu appid: %u port: %u \n", settings_client->get_local_steam_id().ConvertToUint64(), settings_server->get_local_steam_id().ConvertToUint64(), appid, settings_server->get_port());

    if (appid) {
        set_env_variable("SteamAppId", std::to_string(appid));
        set_env_variable("SteamGameId", std::to_string(appid));
    }

    steam_overlay = new Steam_Overlay(settings_client, callback_results_client, callbacks_client, run_every_runcb, network);

    steam_user = new Steam_User(settings_client, local_storage, network, callback_results_client, callbacks_client);
    steam_friends = new Steam_Friends(settings_client, network, callback_results_client, callbacks_client, run_every_runcb, steam_overlay);
    steam_utils = new Steam_Utils(settings_client, callback_results_client, steam_overlay);

    steam_matchmaking = new Steam_Matchmaking(settings_client, network, callback_results_client, callbacks_client, run_every_runcb);
    steam_matchmaking_servers = new Steam_Matchmaking_Servers(settings_client, network);
    steam_user_stats = new Steam_User_Stats(settings_client, local_storage, callback_results_client, callbacks_client, steam_overlay, network);
    steam_apps = new Steam_Apps(settings_client, callback_results_client);
    steam_networking = new Steam_Networking(settings_client, network, callbacks_client, run_every_runcb);
    steam_remote_storage = new Steam_Remote_Storage(settings_client, local_storage, callback_results_client);
    steam_screenshots = new Steam_Screenshots(local_storage, callbacks_client);
    steam_http = new Steam_HTTP(settings_client, network, callback_results_client, callbacks_client);
    steam_controller = new Steam_Controller(settings_client, callback_results_client, callbacks_client, run_every_runcb);
    steam_ugc = new Steam_UGC(settings_client, callback_results_client, callbacks_client);
    steam_applist = new Steam_Applist();
    steam_music = new Steam_Music(callbacks_client);
    steam_musicremote = new Steam_MusicRemote();
    steam_HTMLsurface = new Steam_HTMLsurface(settings_client, network, callback_results_client, callbacks_client);
    steam_inventory = new Steam_Inventory(settings_client, callback_results_client, callbacks_client, run_every_runcb, local_storage);
    steam_video = new Steam_Video();
    steam_parental = new Steam_Parental();
    steam_networking_sockets = new Steam_Networking_Sockets(settings_client, network, callback_results_client, callbacks_client, run_every_runcb, NULL);
    steam_networking_sockets_serialized = new Steam_Networking_Sockets_Serialized(settings_client, network, callback_results_client, callbacks_client, run_every_runcb);
    steam_networking_messages = new Steam_Networking_Messages(settings_client, network, callback_results_client, callbacks_client, run_every_runcb);
    steam_game_coordinator = new Steam_Game_Coordinator(settings_client, network, callback_results_client, callbacks_client, run_every_runcb);
    steam_networking_utils = new Steam_Networking_Utils(settings_client, network, callback_results_client, callbacks_client, run_every_runcb);
    steam_unified_messages = new Steam_Unified_Messages(settings_client, network, callback_results_client, callbacks_client, run_every_runcb);
    steam_game_search = new Steam_Game_Search(settings_client, network, callback_results_client, callbacks_client, run_every_runcb);
    steam_parties = new Steam_Parties(settings_client, network, callback_results_client, callbacks_client, run_every_runcb);
    steam_remoteplay = new Steam_RemotePlay(settings_client, network, callback_results_client, callbacks_client, run_every_runcb);
    steam_tv = new Steam_TV(settings_client, network, callback_results_client, callbacks_client, run_every_runcb);
    steam_gameserveritems = new Steam_GameServerItems(settings_server, network, callback_results_server, callbacks_server);
    steam_useritems = new Steam_UserItems(settings_client, network, callback_results_client, callbacks_client);
    steam_appdisableupdate = new Steam_AppDisableUpdate(settings_client, network, callback_results_client, callbacks_client);
    steam_appticket = new Steam_AppTicket(settings_client, network, callback_results_client, callbacks_client);
    steam_gamestats = new Steam_GameStats(settings_client, network, callback_results_client, callbacks_client);
    steam_billing = new Steam_Billing(settings_client, network, callback_results_client, callbacks_client);

    PRINT_DEBUG("client init gameserver\n");
    steam_gameserver = new Steam_GameServer(settings_server, network, callbacks_server);
    steam_gameserver_utils = new Steam_Utils(settings_server, callback_results_server, steam_overlay);
    steam_gameserverstats = new Steam_GameServerStats(settings_server, network, callback_results_server, callbacks_server);
    steam_gameserver_networking = new Steam_Networking(settings_server, network, callbacks_server, run_every_runcb);
    steam_gameserver_http = new Steam_HTTP(settings_server, network, callback_results_server, callbacks_server);
    steam_gameserver_inventory = new Steam_Inventory(settings_server, callback_results_server, callbacks_server, run_every_runcb, local_storage);
    steam_gameserver_ugc = new Steam_UGC(settings_server, callback_results_server, callbacks_server);
    steam_gameserver_apps = new Steam_Apps(settings_server, callback_results_server);
    steam_gameserver_networking_sockets = new Steam_Networking_Sockets(settings_server, network, callback_results_server, callbacks_server, run_every_runcb, steam_networking_sockets->get_shared_between_client_server());
    steam_gameserver_networking_sockets_serialized = new Steam_Networking_Sockets_Serialized(settings_server, network, callback_results_server, callbacks_server, run_every_runcb);
    steam_gameserver_networking_messages = new Steam_Networking_Messages(settings_server, network, callback_results_server, callbacks_server, run_every_runcb);
    steam_gameserver_game_coordinator = new Steam_Game_Coordinator(settings_server, network, callback_results_server, callbacks_server, run_every_runcb);
    steam_masterserver_updater = new Steam_Masterserver_Updater(settings_server, network, callback_results_server, callbacks_server, run_every_runcb);

    gameserver_has_ipv6_functions = false;

    last_cb_run = 0;
    legacy_client_001 = new Steam_Client_Legacy001(this);
    legacy_client_002 = new Steam_Client_Legacy002(this);
    legacy_client_003 = new Steam_Client_Legacy003(this);
    legacy_client_004 = new Steam_Client_Legacy004(this);
    legacy_client_005 = new Steam_Client_Legacy005(this);
    legacy_client_006 = new Steam_Client_Legacy006(this);
    legacy_client_021 = new Steam_Client_Legacy021(this);
    legacy_client_022 = new Steam_Client_Legacy022(this);
    legacy_client_023 = new Steam_Client_Legacy023(this);
    legacy_user_001 = new Steam_User_Legacy001(steam_user);
    legacy_user_002 = new Steam_User_Legacy002(steam_user);
    legacy_user_004 = new Steam_User_Legacy004(steam_user);
    legacy_user_005 = new Steam_User_Legacy005(steam_user);
    legacy_user_006 = new Steam_User_Legacy006(steam_user);
    legacy_user_007 = new Steam_User_Legacy007(steam_user);
    legacy_user_008 = new Steam_User_Legacy008(steam_user);
    legacy_gameserver_001 = new Steam_GameServer_Legacy001(steam_gameserver);
    legacy_gameserver_002 = new Steam_GameServer_Legacy002(steam_gameserver);
    legacy_gameserver_003 = new Steam_GameServer_Legacy003(steam_gameserver);
    legacy_friends_001 = new Steam_Friends_Legacy001(steam_friends);
    legacy_friends_002 = new Steam_Friends_Legacy002(steam_friends);
    legacy_friends_018 = new Steam_Friends_Legacy018(steam_friends);
    legacy_userstats_001 = new Steam_UserStats_Legacy001(steam_user_stats);
    legacy_userstats_002 = new Steam_UserStats_Legacy002(steam_user_stats);
    legacy_userstats_013 = new Steam_UserStats_Legacy013(steam_user_stats);
    legacy_utils_011 = new Steam_Utils_Legacy011(steam_utils);
    legacy_matchmakingservers_003 = new Steam_MatchmakingServers_Legacy003(steam_matchmaking_servers);
    legacy_apps_009 = new Steam_Apps_Legacy009(steam_apps);
    legacy_remoteplay_002 = new Steam_RemotePlay_Legacy002(steam_remoteplay);
    legacy_remoteplay_003 = new Steam_RemotePlay_Legacy003(steam_remoteplay);
    legacy_remoteplay_004 = new Steam_RemotePlay_Legacy004(steam_remoteplay);
    legacy_timeline_001 = new Steam_Timeline_Legacy001(steam_timeline);
    legacy_timeline_002 = new Steam_Timeline_Legacy002(steam_timeline);
    legacy_timeline_003 = new Steam_Timeline_Legacy003(steam_timeline);
    legacy_timeline_004 = new Steam_Timeline_Legacy004(steam_timeline);
    legacy_networkingsockets_010 = new Steam_NetworkingSockets_Legacy010(steam_networking_sockets);
    legacy_networkingsockets_013 = new Steam_NetworkingSockets_Legacy013(steam_networking_sockets);
    legacy_ugc_011 = new Steam_UGC_Legacy011(steam_ugc);
    legacy_ugc_018 = new Steam_UGC_Legacy018(steam_ugc);
    legacy_ugc_019 = new Steam_UGC_Legacy019(steam_ugc);
    legacy_ugc_020 = new Steam_UGC_Legacy020(steam_ugc);
    legacy_ugc_021 = new Steam_UGC_Legacy021(steam_ugc);

    PRINT_DEBUG("client init end\n");
}

Steam_Client::~Steam_Client()
{
    delete legacy_client_001; legacy_client_001 = NULL;
    delete legacy_client_002; legacy_client_002 = NULL;
    delete legacy_client_003; legacy_client_003 = NULL;
    delete legacy_client_004; legacy_client_004 = NULL;
    delete legacy_client_005; legacy_client_005 = NULL;
    delete legacy_client_006; legacy_client_006 = NULL;
    delete legacy_client_021; legacy_client_021 = NULL;
    delete legacy_client_022; legacy_client_022 = NULL;
    delete legacy_client_023; legacy_client_023 = NULL;
    delete legacy_user_001; legacy_user_001 = NULL;
    delete legacy_user_002; legacy_user_002 = NULL;
    delete legacy_user_004; legacy_user_004 = NULL;
    delete legacy_user_005; legacy_user_005 = NULL;
    delete legacy_user_006; legacy_user_006 = NULL;
    delete legacy_user_007; legacy_user_007 = NULL;
    delete legacy_user_008; legacy_user_008 = NULL;
    delete legacy_gameserver_001; legacy_gameserver_001 = NULL;
    delete legacy_gameserver_002; legacy_gameserver_002 = NULL;
    delete legacy_gameserver_003; legacy_gameserver_003 = NULL;
    delete legacy_friends_001; legacy_friends_001 = NULL;
    delete legacy_friends_002; legacy_friends_002 = NULL;
    delete legacy_friends_018; legacy_friends_018 = NULL;
    delete legacy_userstats_001; legacy_userstats_001 = NULL;
    delete legacy_userstats_002; legacy_userstats_002 = NULL;
    delete legacy_userstats_013; legacy_userstats_013 = NULL;
    delete legacy_utils_011; legacy_utils_011 = NULL;
    delete legacy_matchmakingservers_003; legacy_matchmakingservers_003 = NULL;
    delete legacy_apps_009; legacy_apps_009 = NULL;
    delete legacy_remoteplay_002; legacy_remoteplay_002 = NULL;
    delete legacy_remoteplay_003; legacy_remoteplay_003 = NULL;
    delete legacy_remoteplay_004; legacy_remoteplay_004 = NULL;
    delete legacy_timeline_001; legacy_timeline_001 = NULL;
    delete legacy_timeline_002; legacy_timeline_002 = NULL;
    delete legacy_timeline_003; legacy_timeline_003 = NULL;
    delete legacy_timeline_004; legacy_timeline_004 = NULL;
    delete legacy_networkingsockets_010; legacy_networkingsockets_010 = NULL;
    delete legacy_networkingsockets_013; legacy_networkingsockets_013 = NULL;
    delete legacy_ugc_011; legacy_ugc_011 = NULL;
    delete legacy_ugc_018; legacy_ugc_018 = NULL;
    delete legacy_ugc_019; legacy_ugc_019 = NULL;
    delete legacy_ugc_020; legacy_ugc_020 = NULL;
    delete legacy_ugc_021; legacy_ugc_021 = NULL;

    delete steam_gameserver;
    delete steam_gameserver_utils;
    delete steam_gameserverstats;
    delete steam_gameserver_networking;
    delete steam_gameserver_http;
    delete steam_gameserver_inventory;
    delete steam_gameserver_ugc;
    delete steam_gameserver_apps;
    delete steam_gameserver_networking_sockets;
    delete steam_gameserver_networking_sockets_serialized;
    delete steam_gameserver_networking_messages;
    delete steam_gameserver_game_coordinator;
    delete steam_masterserver_updater;

    delete steam_matchmaking;
    delete steam_matchmaking_servers;
    delete steam_user_stats;
    delete steam_apps;
    delete steam_networking;
    delete steam_remote_storage;
    delete steam_screenshots;
    delete steam_http;
    delete steam_controller;
    delete steam_ugc;
    delete steam_applist;
    delete steam_music;
    delete steam_musicremote;
    delete steam_HTMLsurface;
    delete steam_inventory;
    delete steam_video;
    delete steam_parental;
    delete steam_networking_sockets;
    delete steam_networking_sockets_serialized;
    delete steam_networking_messages;
    delete steam_game_coordinator;
    delete steam_networking_utils;
    delete steam_unified_messages;
    delete steam_game_search;
    delete steam_parties;
    delete steam_remoteplay;
    delete steam_tv;
    delete steam_gameserveritems;
    delete steam_useritems;
    delete steam_appdisableupdate;
    delete steam_appticket;
    delete steam_gamestats;
    delete steam_billing;

    delete steam_utils;
    delete steam_friends;
    delete steam_user;
    delete steam_overlay;

    delete run_every_runcb;
    delete callbacks_server;
    delete callbacks_client;
    delete callback_results_server;
    delete callback_results_client;
    delete network;
}

void Steam_Client::userLogIn()
{
    network->addListenId(settings_client->get_local_steam_id());
    user_logged_in = true;
}

void Steam_Client::serverInit()
{
    server_init = true;
}

bool Steam_Client::IsServerInit()
{
    return server_init;
}

bool Steam_Client::IsUserLogIn()
{
    return user_logged_in;
}

void Steam_Client::serverShutdown()
{
    server_init = false;
}

void Steam_Client::clientShutdown()
{
    user_logged_in = false;
}

void Steam_Client::setAppID(uint32 appid)
{
    std::lock_guard<std::recursive_mutex> lock(global_mutex);
    if (appid && !settings_client->get_local_game_id().AppID()) {
        settings_client->set_game_id(CGameID(appid));
        settings_server->set_game_id(CGameID(appid));
        local_storage->setAppId(appid);
        network->setAppID(appid);
        set_env_variable("SteamAppId", std::to_string(appid));
        set_env_variable("SteamGameId", std::to_string(appid));
    }

    
}

    // Creates a communication pipe to the Steam client.
// NOT THREADSAFE - ensure that no other threads are accessing Steamworks API when calling
HSteamPipe Steam_Client::CreateSteamPipe()
{
    PRINT_DEBUG("CreateSteamPipe\n");
    HSteamPipe pipe = steam_pipe_counter++;
    PRINT_DEBUG("creating pipe %i\n", pipe);

    steam_pipes[pipe] = Steam_Pipe::NO_USER;
    return pipe;
}

// Releases a previously created communications pipe
// NOT THREADSAFE - ensure that no other threads are accessing Steamworks API when calling
bool Steam_Client::BReleaseSteamPipe( HSteamPipe hSteamPipe )
{
    PRINT_DEBUG("BReleaseSteamPipe %i\n", hSteamPipe);
    if (steam_pipes.count(hSteamPipe)) {
        steam_pipes.erase(hSteamPipe);
        return true;
    }

    return false;
}

// connects to an existing global user, failing if none exists
// used by the game to coordinate with the steamUI
// NOT THREADSAFE - ensure that no other threads are accessing Steamworks API when calling
HSteamUser Steam_Client::ConnectToGlobalUser( HSteamPipe hSteamPipe )
{
    PRINT_DEBUG("ConnectToGlobalUser %i\n", hSteamPipe);
    if (!steam_pipes.count(hSteamPipe)) {
        return 0;
    }

    userLogIn();
#ifdef EMU_OVERLAY
    if(!settings_client->disable_overlay)
        steam_overlay->SetupOverlay();
#endif
    steam_pipes[hSteamPipe] = Steam_Pipe::CLIENT;
    return CLIENT_HSTEAMUSER;
}

// used by game servers, create a steam user that won't be shared with anyone else
// NOT THREADSAFE - ensure that no other threads are accessing Steamworks API when calling
HSteamUser Steam_Client::CreateLocalUser( HSteamPipe *phSteamPipe, EAccountType eAccountType )
{
    PRINT_DEBUG("CreateLocalUser %p %i\n", phSteamPipe, eAccountType);
    //if (eAccountType == k_EAccountTypeIndividual) {
        //Is this actually used?
        //if (phSteamPipe) *phSteamPipe = CLIENT_STEAM_PIPE;
        //return CLIENT_HSTEAMUSER;
    //} else { //k_EAccountTypeGameServer
    serverInit();

    HSteamPipe pipe = CreateSteamPipe();
    if (phSteamPipe) *phSteamPipe = pipe;
    steam_pipes[pipe] = Steam_Pipe::SERVER;
    steamclient_server_inited = true;
    return SERVER_HSTEAMUSER;
    //}
}

HSteamUser Steam_Client::CreateLocalUser( HSteamPipe *phSteamPipe )
{
    return CreateLocalUser(phSteamPipe, k_EAccountTypeGameServer);
}

// removes an allocated user
// NOT THREADSAFE - ensure that no other threads are accessing Steamworks API when calling
void Steam_Client::ReleaseUser( HSteamPipe hSteamPipe, HSteamUser hUser )
{
    PRINT_DEBUG("ReleaseUser\n");
    if (hUser == SERVER_HSTEAMUSER && steam_pipes.count(hSteamPipe)) {
        steamclient_server_inited = false;
    }
}

// retrieves the ISteamUser interface associated with the handle
ISteamUser *Steam_Client::GetISteamUser( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamUser %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;

    // Old SteamUser versions have different vtable layouts than ISteamUser009+. Return ABI-correct adapters.
    if (steam_interface_version_matches(pchVersion, "SteamUser001")) {
        return (ISteamUser *)(void *)legacy_user_001;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser002")) {
        return (ISteamUser *)(void *)legacy_user_002;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser004")) {
        return (ISteamUser *)(void *)legacy_user_004;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser005")) {
        return (ISteamUser *)(void *)legacy_user_005;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser006")) {
        return (ISteamUser *)(void *)legacy_user_006;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser007")) {
        return (ISteamUser *)(void *)legacy_user_007;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser008")) {
        return (ISteamUser *)(void *)legacy_user_008;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser009")) {
        return (ISteamUser *)(void *)(ISteamUser009 *)steam_user;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser010")) {
        return (ISteamUser *)(void *)(ISteamUser010 *)steam_user;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser011")) {
        return (ISteamUser *)(void *)(ISteamUser011 *)steam_user;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser012")) {
        return (ISteamUser *)(void *)(ISteamUser012 *)steam_user;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser013")) {
        return (ISteamUser *)(void *)(ISteamUser013 *)steam_user;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser014")) {
        return (ISteamUser *)(void *)(ISteamUser014 *)steam_user;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser015")) {
        return (ISteamUser *)(void *)(ISteamUser015 *)steam_user;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser016")) {
        return (ISteamUser *)(void *)(ISteamUser016 *)steam_user;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser017")) {
        return (ISteamUser *)(void *)(ISteamUser017 *)steam_user;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser018")) {
        return (ISteamUser *)(void *)(ISteamUser018 *)steam_user;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser019")) {
        return (ISteamUser *)(void *)(ISteamUser019 *)steam_user;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser020")) {
        return (ISteamUser *)(void *)(ISteamUser020 *)steam_user;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser021")) {
        return (ISteamUser *)(void *)(ISteamUser021 *)steam_user;
    } else if (steam_interface_version_matches(pchVersion, "SteamUser022")) {
        return (ISteamUser *)(void *)(ISteamUser022 *)steam_user;
    } else if (steam_interface_version_matches(pchVersion, STEAMUSER_INTERFACE_VERSION)) {
        return (ISteamUser *)(void *)(ISteamUser *)steam_user;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_user;
}

// retrieves the ISteamGameServer interface associated with the handle
ISteamGameServer *Steam_Client::GetISteamGameServer( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamGameServer %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;

    // Old SteamGameServer versions have different vtable layouts than ISteamGameServer004+. Return ABI-correct adapters.
    if (steam_interface_version_matches(pchVersion, "SteamGameServer001")) {
        return (ISteamGameServer *)(void *)legacy_gameserver_001;
    } else if (steam_interface_version_matches(pchVersion, "SteamGameServer002")) {
        return (ISteamGameServer *)(void *)legacy_gameserver_002;
    } else if (steam_interface_version_matches(pchVersion, "SteamGameServer003")) {
        return (ISteamGameServer *)(void *)legacy_gameserver_003;
    } else if (steam_interface_version_matches(pchVersion, "SteamGameServer004")) {
        return (ISteamGameServer *)(void *)(ISteamGameServer004 *)steam_gameserver;
    } else if (steam_interface_version_matches(pchVersion, "SteamGameServer005")) {
        return (ISteamGameServer *)(void *)(ISteamGameServer005 *)steam_gameserver;
    } else if (steam_interface_version_matches(pchVersion, "SteamGameServer006") ||
               steam_interface_version_matches(pchVersion, "SteamGameServer007")) {
        PRINT_DEBUG("Requested SteamGameServer interface %s is unavailable: no matching local SDK declaration or verified vtable spec; returning NULL\n", pchVersion);
        return NULL;
    } else if (steam_interface_version_matches(pchVersion, "SteamGameServer008")) {
        return (ISteamGameServer *)(void *)(ISteamGameServer008 *)steam_gameserver;
    } else if (steam_interface_version_matches(pchVersion, "SteamGameServer009")) {
        return (ISteamGameServer *)(void *)(ISteamGameServer009 *)steam_gameserver;
    } else if (steam_interface_version_matches(pchVersion, "SteamGameServer010")) {
        return (ISteamGameServer *)(void *)(ISteamGameServer010 *)steam_gameserver;
    } else if (steam_interface_version_matches(pchVersion, "SteamGameServer011")) {
        return (ISteamGameServer *)(void *)(ISteamGameServer011 *)steam_gameserver;
    } else if (steam_interface_version_matches(pchVersion, "SteamGameServer012")) {
        return (ISteamGameServer *)(void *)(ISteamGameServer012 *)steam_gameserver;
    } else if (steam_interface_version_matches(pchVersion, "SteamGameServer013")) {
        gameserver_has_ipv6_functions = true;
        return (ISteamGameServer *)(void *)(ISteamGameServer013 *)steam_gameserver;
    } else if (steam_interface_version_matches(pchVersion, "SteamGameServer014")) {
        gameserver_has_ipv6_functions = true;
        return (ISteamGameServer *)(void *)(ISteamGameServer014 *)steam_gameserver;
    } else if (steam_interface_version_matches(pchVersion, STEAMGAMESERVER_INTERFACE_VERSION)) {
        gameserver_has_ipv6_functions = true;
        return (ISteamGameServer *)(void *)(ISteamGameServer *)steam_gameserver;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");

        return NULL;
    }

    return steam_gameserver;
}

// set the local IP and Port to bind to
// this must be set before CreateLocalUser()
void Steam_Client::SetLocalIPBinding( uint32 unIP, uint16 usPort )
{
    PRINT_DEBUG("SetLocalIPBinding old %u %hu\n", unIP, usPort);
}

void Steam_Client::SetLocalIPBinding( const SteamIPAddress_t &unIP, uint16 usPort )
{
    PRINT_DEBUG("SetLocalIPBinding %i %u %hu\n", unIP.m_eType, unIP.m_unIPv4, usPort);
}

// returns the ISteamFriends interface
ISteamFriends *Steam_Client::GetISteamFriends( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamFriends %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;

    // SteamFriends001/002 have different vtable layouts than ISteamFriends003+; use ABI-correct adapters.
    if (steam_interface_version_matches(pchVersion, "SteamFriends001")) {
        return (ISteamFriends *)(void *)legacy_friends_001;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends002")) {
        return (ISteamFriends *)(void *)legacy_friends_002;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends003")) {
        return (ISteamFriends *)(void *)(ISteamFriends003 *)steam_friends;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends004")) {
        return (ISteamFriends *)(void *)(ISteamFriends004 *)steam_friends;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends005")) {
        return (ISteamFriends *)(void *)(ISteamFriends005 *)steam_friends;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends006")) {
        return (ISteamFriends *)(void *)(ISteamFriends006 *)steam_friends;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends007")) {
        return (ISteamFriends *)(void *)(ISteamFriends007 *)steam_friends;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends008")) {
        return (ISteamFriends *)(void *)(ISteamFriends008 *)steam_friends;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends009")) {
        return (ISteamFriends *)(void *)(ISteamFriends009 *)steam_friends;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends010")) {
        return (ISteamFriends *)(void *)(ISteamFriends010 *)steam_friends;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends011")) {
        return (ISteamFriends *)(void *)(ISteamFriends011 *)steam_friends;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends012")) {
        return (ISteamFriends *)(void *)(ISteamFriends012 *)steam_friends;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends013")) {
        return (ISteamFriends *)(void *)(ISteamFriends013 *)steam_friends;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends014")) {
        return (ISteamFriends *)(void *)(ISteamFriends014 *)steam_friends;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends015")) {
        return (ISteamFriends *)(void *)(ISteamFriends015 *)steam_friends;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends016")) {
        return (ISteamFriends *)(void *)(ISteamFriends016 *)steam_friends;
    } else if (steam_interface_version_matches(pchVersion, "SteamFriends018")) {
        return (ISteamFriends *)(void *)legacy_friends_018;
    } else if (steam_interface_version_matches(pchVersion, STEAMFRIENDS_INTERFACE_VERSION)) {
        return (ISteamFriends *)(void *)(ISteamFriends *)steam_friends;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_friends;
}

// returns the ISteamUtils interface
ISteamUtils *Steam_Client::GetISteamUtils( HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamUtils %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe)) return NULL;

    Steam_Utils *steam_utils_temp;

    if (steam_pipes[hSteamPipe] == Steam_Pipe::SERVER) {
        steam_utils_temp = steam_gameserver_utils;
    } else {
        steam_utils_temp = steam_utils;
    }

    // SteamUtils001/002 match the initial slots of the local ISteamUtils002 vtable.
    if (steam_interface_version_matches(pchVersion, "SteamUtils001")) {
        return (ISteamUtils *)(void *)(ISteamUtils002 *)steam_utils_temp;
    } else if (steam_interface_version_matches(pchVersion, "SteamUtils002")) {
        return (ISteamUtils *)(void *)(ISteamUtils002 *)steam_utils_temp;
    } else if (steam_interface_version_matches(pchVersion, "SteamUtils003")) {
        return (ISteamUtils *)(void *)(ISteamUtils003 *)steam_utils_temp;
    } else if (steam_interface_version_matches(pchVersion, "SteamUtils004")) {
        return (ISteamUtils *)(void *)(ISteamUtils004 *)steam_utils_temp;
    } else if (steam_interface_version_matches(pchVersion, "SteamUtils005")) {
        return (ISteamUtils *)(void *)(ISteamUtils005 *)steam_utils_temp;
    } else if (steam_interface_version_matches(pchVersion, "SteamUtils006")) {
        return (ISteamUtils *)(void *)(ISteamUtils006 *)steam_utils_temp;
    } else if (steam_interface_version_matches(pchVersion, "SteamUtils007")) {
        return (ISteamUtils *)(void *)(ISteamUtils007 *)steam_utils_temp;
    } else if (steam_interface_version_matches(pchVersion, "SteamUtils008")) {
        return (ISteamUtils *)(void *)(ISteamUtils008 *)steam_utils_temp;
    } else if (steam_interface_version_matches(pchVersion, "SteamUtils009")) {
        return (ISteamUtils *)(void *)(ISteamUtils009 *)steam_utils_temp;
    } else if (steam_interface_version_matches(pchVersion, "SteamUtils011")) {
        return (ISteamUtils *)(void *)legacy_utils_011;
    } else if (steam_interface_version_matches(pchVersion, STEAMUTILS_INTERFACE_VERSION)) {
        return (ISteamUtils *)(void *)(ISteamUtils *)steam_utils_temp;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_utils_temp;
}

// returns the ISteamMatchmaking interface
ISteamMatchmaking *Steam_Client::GetISteamMatchmaking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamMatchmaking %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;

    if (steam_interface_version_matches(pchVersion, "SteamMatchMaking001")) {
        //TODO
        return (ISteamMatchmaking *)(void *)(ISteamMatchmaking002 *)steam_matchmaking;
    } else if (steam_interface_version_matches(pchVersion, "SteamMatchMaking002")) {
        return (ISteamMatchmaking *)(void *)(ISteamMatchmaking002 *)steam_matchmaking;
    } else if (steam_interface_version_matches(pchVersion, "SteamMatchMaking003")) {
        return (ISteamMatchmaking *)(void *)(ISteamMatchmaking003 *)steam_matchmaking;
    } else if (steam_interface_version_matches(pchVersion, "SteamMatchMaking004")) {
        return (ISteamMatchmaking *)(void *)(ISteamMatchmaking004 *)steam_matchmaking;
    } else if (steam_interface_version_matches(pchVersion, "SteamMatchMaking005")) {
        return (ISteamMatchmaking *)(void *)(ISteamMatchmaking005 *)steam_matchmaking;
    } else if (steam_interface_version_matches(pchVersion, "SteamMatchMaking006")) {
        return (ISteamMatchmaking *)(void *)(ISteamMatchmaking006 *)steam_matchmaking;
    } else if (steam_interface_version_matches(pchVersion, "SteamMatchMaking007")) {
        return (ISteamMatchmaking *)(void *)(ISteamMatchmaking007 *)steam_matchmaking;
    } else if (steam_interface_version_matches(pchVersion, "SteamMatchMaking008")) {
        return (ISteamMatchmaking *)(void *)(ISteamMatchmaking008 *)steam_matchmaking;
    } else if (steam_interface_version_matches(pchVersion, STEAMMATCHMAKING_INTERFACE_VERSION)) {
        return (ISteamMatchmaking *)(void *)(ISteamMatchmaking *)steam_matchmaking;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }


    return steam_matchmaking;
}

// returns the ISteamMatchmakingServers interface
ISteamMatchmakingServers *Steam_Client::GetISteamMatchmakingServers( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamMatchmakingServers %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;

    if (steam_interface_version_matches(pchVersion, "SteamMatchMakingServers001")) {
        return (ISteamMatchmakingServers *)(void *)(ISteamMatchmakingServers001 *)steam_matchmaking_servers;
    } else if (steam_interface_version_matches(pchVersion, "SteamMatchMakingServers003")) {
        return (ISteamMatchmakingServers *)(void *)legacy_matchmakingservers_003;
    } else if (steam_interface_version_matches(pchVersion, STEAMMATCHMAKINGSERVERS_INTERFACE_VERSION)) {
        return steam_matchmaking_servers;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_matchmaking_servers;
}

// returns the a generic interface
void *Steam_Client::GetISteamGenericInterface( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamGenericInterface %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe)) return NULL;

    bool server = false;
    if (steam_pipes[hSteamPipe] == Steam_Pipe::SERVER) {
        server = true;
    } else {
        if ((strstr(pchVersion, "SteamNetworkingUtils") != pchVersion) && (strstr(pchVersion, "SteamUtils") != pchVersion)) {
            if (!hSteamUser) return NULL;
        }
    }

    if (strstr(pchVersion, "SteamNetworkingSocketsSerialized") == pchVersion) {
        Steam_Networking_Sockets_Serialized *steam_networking_sockets_serialized_temp;
        if (server) {
            steam_networking_sockets_serialized_temp = steam_gameserver_networking_sockets_serialized;
        } else {
            steam_networking_sockets_serialized_temp = steam_networking_sockets_serialized;
        }

        if (steam_interface_version_matches(pchVersion, "SteamNetworkingSocketsSerialized002")) {
            return (void *)(ISteamNetworkingSocketsSerialized002 *)steam_networking_sockets_serialized_temp;
        } else if (steam_interface_version_matches(pchVersion, "SteamNetworkingSocketsSerialized003")) {
            return (void *)(ISteamNetworkingSocketsSerialized003 *)steam_networking_sockets_serialized_temp;
        } else if (steam_interface_version_matches(pchVersion, "SteamNetworkingSocketsSerialized004")) {
            return (void *)(ISteamNetworkingSocketsSerialized004 *)steam_networking_sockets_serialized_temp;
        } else if (steam_interface_version_matches(pchVersion, "SteamNetworkingSocketsSerialized005")) {
            return (void *)(ISteamNetworkingSocketsSerialized005 *)steam_networking_sockets_serialized_temp;
        } else {
            PRINT_DEBUG("Unsupported/unknown %s; returning NULL\n", pchVersion);
            return NULL;
        }
    } else if (strstr(pchVersion, "SteamNetworkingSockets") == pchVersion) {
        Steam_Networking_Sockets *steam_networking_sockets_temp;
        if (server) {
            steam_networking_sockets_temp = steam_gameserver_networking_sockets;
        } else {
            steam_networking_sockets_temp = steam_networking_sockets;
        }

        if (steam_interface_version_matches(pchVersion, "SteamNetworkingSockets001")) {
            return (void *)(ISteamNetworkingSockets001 *) steam_networking_sockets_temp;
        } else if (steam_interface_version_matches(pchVersion, "SteamNetworkingSockets002")) {
            return (void *)(ISteamNetworkingSockets002 *) steam_networking_sockets_temp;
        } else if (steam_interface_version_matches(pchVersion, "SteamNetworkingSockets003")) {
            return (void *)(ISteamNetworkingSockets003 *) steam_networking_sockets_temp;
        } else if (steam_interface_version_matches(pchVersion, "SteamNetworkingSockets004")) {
            return (void *)(ISteamNetworkingSockets004 *) steam_networking_sockets_temp;
        } else if (steam_interface_version_matches(pchVersion, "SteamNetworkingSockets006")) {
            return (void *)(ISteamNetworkingSockets006 *) steam_networking_sockets_temp;
        } else if (steam_interface_version_matches(pchVersion, "SteamNetworkingSockets008")) {
            return (void *)(ISteamNetworkingSockets008 *) steam_networking_sockets_temp;
        } else if (steam_interface_version_matches(pchVersion, "SteamNetworkingSockets009")) {
            return (void *)(ISteamNetworkingSockets009 *) steam_networking_sockets_temp;
        } else if (steam_interface_version_matches(pchVersion, "SteamNetworkingSockets010")) {
            return (void *)legacy_networkingsockets_010;
        } else if (steam_interface_version_matches(pchVersion, "SteamNetworkingSockets013")) {
            // v013 differs from v012 at slot 12 (SendMessages adds bDeleteFailedMessages) and slot 19 param naming; use ABI-correct adapter.
            return (void *)legacy_networkingsockets_013;
        } else if (steam_interface_version_matches(pchVersion, STEAMNETWORKINGSOCKETS_INTERFACE_VERSION)) {
            return (void *)(ISteamNetworkingSockets *) steam_networking_sockets_temp;
        } else {
            PRINT_DEBUG("Unsupported/unknown %s; returning NULL\n", pchVersion);
            return NULL;
        }
    } else if (strstr(pchVersion, "SteamNetworkingMessages") == pchVersion) {
        Steam_Networking_Messages *steam_networking_messages_temp;
        if (server) {
            steam_networking_messages_temp = steam_gameserver_networking_messages;
        } else {
            steam_networking_messages_temp = steam_networking_messages;
        }

        if (steam_interface_version_matches(pchVersion, STEAMNETWORKINGMESSAGES_INTERFACE_VERSION)) {
            return (void *)(ISteamNetworkingMessages *)steam_networking_messages_temp;
        }
        PRINT_DEBUG("Unsupported/unknown %s; returning NULL\n", pchVersion);
        return NULL;
    } else if (strstr(pchVersion, "SteamGameCoordinator") == pchVersion) {
        Steam_Game_Coordinator *steam_game_coordinator_temp;
        if (server) {
            steam_game_coordinator_temp = steam_gameserver_game_coordinator;
        } else {
            steam_game_coordinator_temp = steam_game_coordinator;
        }

        if (steam_interface_version_matches(pchVersion, "SteamGameCoordinator001")) {
            return (void *)(ISteamGameCoordinator *)steam_game_coordinator_temp;
        } else if (steam_interface_version_matches(pchVersion, STEAMGAMECOORDINATOR_INTERFACE_VERSION)) {
            return (void *)(ISteamGameCoordinator *)steam_game_coordinator_temp;
        }
        PRINT_DEBUG("Unsupported/unknown %s; returning NULL\n", pchVersion);
        return NULL;
    } else if (strstr(pchVersion, "STEAMTV_INTERFACE") == pchVersion || strstr(pchVersion, "SteamTV") == pchVersion) {
        if (steam_interface_version_matches(pchVersion, STEAMTV_INTERFACE_VERSION)) {
            return (void *)(ISteamTV *)steam_tv;
        }
        PRINT_DEBUG("Unsupported/unknown %s; returning NULL\n", pchVersion);
        return NULL;
    } else if (strstr(pchVersion, "STEAMTIMELINE_INTERFACE") == pchVersion) {
        return GetISteamTimeline(hSteamUser, hSteamPipe, pchVersion);
    // SKYNET spec coverage: legacy-era families (pre-2016 games probe these).
    // Dispatched by version string in both eras; modern games never ask.
    } else if (strstr(pchVersion, "STEAMGAMESERVERITEMS_INTERFACE_VERSION") == pchVersion) {
        // GameServerItems is a server-side interface; do not hand it out from a client pipe.
        if (!server) {
            PRINT_DEBUG("SteamGameServerItems requested from a client pipe\n");
            return NULL;
        }
        if (steam_interface_version_matches(pchVersion, "STEAMGAMESERVERITEMS_INTERFACE_VERSION001")) {
            return (void *)(ISteamGameServerItems001 *)steam_gameserveritems;
        } else if (steam_interface_version_matches(pchVersion, "STEAMGAMESERVERITEMS_INTERFACE_VERSION002")) {
            return (void *)(ISteamGameServerItems002 *)steam_gameserveritems;
        } else if (steam_interface_version_matches(pchVersion, "STEAMGAMESERVERITEMS_INTERFACE_VERSION003")) {
            return (void *)(ISteamGameServerItems003 *)steam_gameserveritems;
        } else if (steam_interface_version_matches(pchVersion, "STEAMGAMESERVERITEMS_INTERFACE_VERSION004")) {
            return (void *)(ISteamGameServerItems004 *)steam_gameserveritems;
        }
        PRINT_DEBUG("Unsupported/unknown %s; returning NULL\n", pchVersion);
        return NULL;
    } else if (strstr(pchVersion, "STEAMUSERITEMS_INTERFACE_VERSION") == pchVersion) {
        if (steam_interface_version_matches(pchVersion, "STEAMUSERITEMS_INTERFACE_VERSION001")) {
            return (void *)(ISteamUserItems001 *)steam_useritems;
        } else if (steam_interface_version_matches(pchVersion, "STEAMUSERITEMS_INTERFACE_VERSION002")) {
            return (void *)(ISteamUserItems002 *)steam_useritems;
        } else if (steam_interface_version_matches(pchVersion, "STEAMUSERITEMS_INTERFACE_VERSION003")) {
            return (void *)(ISteamUserItems003 *)steam_useritems;
        } else if (steam_interface_version_matches(pchVersion, "STEAMUSERITEMS_INTERFACE_VERSION004")) {
            return (void *)(ISteamUserItems004 *)steam_useritems;
        }
        PRINT_DEBUG("Unsupported/unknown %s; returning NULL\n", pchVersion);
        return NULL;
    } else if (strstr(pchVersion, "SteamAppDisableUpdate") == pchVersion) {
        if (!steam_interface_version_matches(pchVersion, "SteamAppDisableUpdate001")) {
            PRINT_DEBUG("Unsupported/unknown %s; returning NULL\n", pchVersion);
            return NULL;
        }
        return (void *)(ISteamAppDisableUpdate *)steam_appdisableupdate;
    } else if (strstr(pchVersion, "STEAMAPPTICKET_INTERFACE_VERSION") == pchVersion) {
        if (!steam_interface_version_matches(pchVersion, STEAMAPPTICKET_INTERFACE_VERSION)) {
            PRINT_DEBUG("Unsupported/unknown %s; returning NULL\n", pchVersion);
            return NULL;
        }
        return (void *)(ISteamAppTicket *)steam_appticket;
    } else if (strstr(pchVersion, "SteamGameStats") == pchVersion) {
        if (!steam_interface_version_matches(pchVersion, "SteamGameStats001")) {
            PRINT_DEBUG("Unsupported/unknown %s; returning NULL\n", pchVersion);
            return NULL;
        }
        return (void *)(ISteamGameStats *)steam_gamestats;
    } else if (strstr(pchVersion, "SteamBilling") == pchVersion) {
        PRINT_DEBUG("SteamBilling002 is unavailable: complete method signatures are not verified; returning NULL\n");
        return NULL;
    } else if (strstr(pchVersion, "SteamNetworkingFakeUDPPort") == pchVersion) {
        // SKYNET spec STEAMNETWORKINGFAKEUDPPORT...001: port objects are
        // created via ISteamNetworkingSockets::CreateFakeUDPPort, they are
        // not handed out by CreateInterface. Recognise the name, return NULL.
        PRINT_DEBUG("SteamNetworkingFakeUDPPort001 requested via CreateInterface; use CreateFakeUDPPort instead\n");
        return NULL;
    } else if (strstr(pchVersion, "SteamNetworkingUtils") == pchVersion) {
            if (steam_interface_version_matches(pchVersion, "SteamNetworkingUtils001")) {
                return (void *)(ISteamNetworkingUtils001 *)steam_networking_utils;
            } else if (steam_interface_version_matches(pchVersion, "SteamNetworkingUtils002")) {
                return (void *)(ISteamNetworkingUtils002 *)steam_networking_utils;
            } else if (steam_interface_version_matches(pchVersion, "SteamNetworkingUtils003")) {
                return (void *)(ISteamNetworkingUtils003 *)steam_networking_utils;
            } else if (steam_interface_version_matches(pchVersion, STEAMNETWORKINGUTILS_INTERFACE_VERSION)) {
                return (void *)(ISteamNetworkingUtils *)steam_networking_utils;
            } else {
                PRINT_DEBUG("Unsupported/unknown %s; returning NULL\n", pchVersion);
                return NULL;
            }
    } else if (strstr(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION") == pchVersion) {
        return GetISteamRemoteStorage(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "SteamGameServerStats") == pchVersion) {
        return GetISteamGameServerStats(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "SteamMatchMakingServers") == pchVersion) {
        return GetISteamMatchmakingServers(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "SteamFriends") == pchVersion) {
        return GetISteamFriends(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "SteamMatchMaking") == pchVersion) {
        return GetISteamMatchmaking(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "SteamController") == pchVersion || strstr(pchVersion, "STEAMCONTROLLER_INTERFACE_VERSION") == pchVersion) {
        return GetISteamController(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "STEAMUGC_INTERFACE_VERSION") == pchVersion) {
        return GetISteamUGC(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "STEAMINVENTORY_INTERFACE") == pchVersion) {
        return GetISteamInventory(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "STEAMUSERSTATS_INTERFACE_VERSION") == pchVersion) {
        return GetISteamUserStats(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "SteamUser") == pchVersion) {
        return GetISteamUser(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "SteamNetworking") == pchVersion) {
        return GetISteamNetworking(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "SteamGameServer") == pchVersion) {
        return GetISteamGameServer(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "SteamUtils") == pchVersion) {
        return GetISteamUtils(hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "STEAMAPPS_INTERFACE_VERSION") == pchVersion) {
        return GetISteamApps(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "STEAMSCREENSHOTS_INTERFACE_VERSION") == pchVersion) {
        return GetISteamScreenshots(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "STEAMHTTP_INTERFACE_VERSION") == pchVersion) {
        return GetISteamHTTP(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "STEAMUNIFIEDMESSAGES_INTERFACE_VERSION") == pchVersion) {
        return DEPRECATED_GetISteamUnifiedMessages(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "STEAMAPPLIST_INTERFACE_VERSION") == pchVersion) {
        return GetISteamAppList(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "STEAMMUSIC_INTERFACE_VERSION") == pchVersion) {
        return GetISteamMusic(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "STEAMMUSICREMOTE_INTERFACE_VERSION") == pchVersion) {
        return GetISteamMusicRemote(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "STEAMHTMLSURFACE_INTERFACE_VERSION") == pchVersion) {
        return GetISteamHTMLSurface(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "STEAMVIDEO_INTERFACE") == pchVersion) {
        return GetISteamVideo(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "SteamMasterServerUpdater") == pchVersion) {
        return GetISteamMasterServerUpdater(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "SteamMatchGameSearch") == pchVersion) {
        return GetISteamGameSearch(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "SteamParties") == pchVersion) {
        return GetISteamParties(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "SteamInput") == pchVersion) {
        return GetISteamInput(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "STEAMREMOTEPLAY_INTERFACE_VERSION") == pchVersion) {
        return GetISteamRemotePlay(hSteamUser, hSteamPipe, pchVersion);
    } else if (strstr(pchVersion, "STEAMPARENTALSETTINGS_INTERFACE_VERSION") == pchVersion) {
        return GetISteamParentalSettings(hSteamUser, hSteamPipe, pchVersion);
    } else {
        PRINT_DEBUG("GetISteamGenericInterface: no known interface family for %s\n", pchVersion ? pchVersion : "(null)");
        //TODO: all the interfaces
        return NULL;
    }
}

// returns the ISteamUserStats interface
ISteamUserStats *Steam_Client::GetISteamUserStats( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamUserStats %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;

    if (steam_interface_version_matches(pchVersion, "STEAMUSERSTATS_INTERFACE_VERSION001")) {
        return (ISteamUserStats *)(void *)legacy_userstats_001;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUSERSTATS_INTERFACE_VERSION002")) {
        return (ISteamUserStats *)(void *)legacy_userstats_002;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUSERSTATS_INTERFACE_VERSION003")) {
        return (ISteamUserStats *)(void *)(ISteamUserStats003 *)steam_user_stats;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUSERSTATS_INTERFACE_VERSION004")) {
        return (ISteamUserStats *)(void *)(ISteamUserStats004 *)steam_user_stats;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUSERSTATS_INTERFACE_VERSION005")) {
        return (ISteamUserStats *)(void *)(ISteamUserStats005 *)steam_user_stats;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUSERSTATS_INTERFACE_VERSION006")) {
        return (ISteamUserStats *)(void *)(ISteamUserStats006 *)steam_user_stats;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUSERSTATS_INTERFACE_VERSION007")) {
        return (ISteamUserStats *)(void *)(ISteamUserStats007 *)steam_user_stats;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUSERSTATS_INTERFACE_VERSION008")) {
        return (ISteamUserStats *)(void *)(ISteamUserStats008 *)steam_user_stats;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUSERSTATS_INTERFACE_VERSION009")) {
        return (ISteamUserStats *)(void *)(ISteamUserStats009 *)steam_user_stats;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUSERSTATS_INTERFACE_VERSION010")) {
        return (ISteamUserStats *)(void *)(ISteamUserStats010 *)steam_user_stats;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUSERSTATS_INTERFACE_VERSION011")) {
        return (ISteamUserStats *)(void *)(ISteamUserStats011 *)steam_user_stats;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUSERSTATS_INTERFACE_VERSION012")) {
        return (ISteamUserStats *)(void *)(ISteamUserStats *)steam_user_stats;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUSERSTATS_INTERFACE_VERSION013")) {
        return (ISteamUserStats *)(void *)legacy_userstats_013;
    } else if (steam_interface_version_matches(pchVersion, STEAMUSERSTATS_INTERFACE_VERSION)) {
        return (ISteamUserStats *)(void *)(ISteamUserStats *)steam_user_stats;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_user_stats;
}

// returns the ISteamGameServerStats interface
ISteamGameServerStats *Steam_Client::GetISteamGameServerStats( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamGameServerStats %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamuser) return NULL;
    if (!steam_interface_version_matches(pchVersion, STEAMGAMESERVERSTATS_INTERFACE_VERSION)) {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_gameserverstats;
}

// returns apps interface
ISteamApps *Steam_Client::GetISteamApps( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamApps %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;

    Steam_Apps *steam_apps_temp;

    if (steam_pipes[hSteamPipe] == Steam_Pipe::SERVER) {
        steam_apps_temp = steam_gameserver_apps;
    } else {
        steam_apps_temp = steam_apps;
    }
    if (steam_interface_version_matches(pchVersion, "STEAMAPPS_INTERFACE_VERSION001")) {
        return (ISteamApps *)(void *)(ISteamApps001 *)steam_apps_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMAPPS_INTERFACE_VERSION002")) {
        return (ISteamApps *)(void *)(ISteamApps002 *)steam_apps_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMAPPS_INTERFACE_VERSION003")) {
        return (ISteamApps *)(void *)(ISteamApps003 *)steam_apps_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMAPPS_INTERFACE_VERSION004")) {
        return (ISteamApps *)(void *)(ISteamApps004 *)steam_apps_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMAPPS_INTERFACE_VERSION005")) {
        return (ISteamApps *)(void *)(ISteamApps005 *)steam_apps_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMAPPS_INTERFACE_VERSION006")) {
        return (ISteamApps *)(void *)(ISteamApps006 *)steam_apps_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMAPPS_INTERFACE_VERSION007")) {
        return (ISteamApps *)(void *)(ISteamApps007 *)steam_apps_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMAPPS_INTERFACE_VERSION008")) {
        return (ISteamApps *)(void *)(ISteamApps *)steam_apps_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMAPPS_INTERFACE_VERSION009")) {
        return (ISteamApps *)(void *)legacy_apps_009;
    } else if (steam_interface_version_matches(pchVersion, STEAMAPPS_INTERFACE_VERSION)) {
        return (ISteamApps *)(void *)(ISteamApps *)steam_apps_temp;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_apps;
}

// networking
ISteamNetworking *Steam_Client::GetISteamNetworking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamNetworking %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;

    Steam_Networking *steam_networking_temp;

    if (steam_pipes[hSteamPipe] == Steam_Pipe::SERVER) {
        steam_networking_temp = steam_gameserver_networking;
    } else {
        steam_networking_temp = steam_networking;
    }

    if (steam_interface_version_matches(pchVersion, "SteamNetworking001")) {
        return (ISteamNetworking *)(void *)(ISteamNetworking001 *)steam_networking_temp;
    } else if (steam_interface_version_matches(pchVersion, "SteamNetworking002")) {
        return (ISteamNetworking *)(void *)(ISteamNetworking002 *)steam_networking_temp;
    } else if (steam_interface_version_matches(pchVersion, "SteamNetworking003")) {
        return (ISteamNetworking *)(void *)(ISteamNetworking003 *)steam_networking_temp;
    } else if (steam_interface_version_matches(pchVersion, "SteamNetworking004")) {
        return (ISteamNetworking *)(void *)(ISteamNetworking004 *)steam_networking_temp;
    } else if (steam_interface_version_matches(pchVersion, "SteamNetworking005")) {
        return (ISteamNetworking *)(void *)(ISteamNetworking005 *)steam_networking_temp;
    } else if (steam_interface_version_matches(pchVersion, STEAMNETWORKING_INTERFACE_VERSION)) {
        return (ISteamNetworking *)(void *)(ISteamNetworking *)steam_networking_temp;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_networking_temp;
}

// remote storage
ISteamRemoteStorage *Steam_Client::GetISteamRemoteStorage( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamRemoteStorage %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamuser) return NULL;

    if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION001")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage001 *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION002")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage002 *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION003")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage003 *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION004")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage004 *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION005")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage005 *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION006")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage006 *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION007")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage007 *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION008")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage008 *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION009")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage009 *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION010")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage010 *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION011")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage011 *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION012")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage012 *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION013")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage013 *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION014")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage014 *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTESTORAGE_INTERFACE_VERSION015")) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage *)steam_remote_storage;
    } else if (steam_interface_version_matches(pchVersion, STEAMREMOTESTORAGE_INTERFACE_VERSION)) {
        return (ISteamRemoteStorage *)(void *)(ISteamRemoteStorage *)steam_remote_storage;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_remote_storage;
}

// user screenshots
ISteamScreenshots *Steam_Client::GetISteamScreenshots( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamScreenshots %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamuser) return NULL;
    // The six SteamScreenshots001 slots match the initial six slots of local v003.
    if (steam_interface_version_matches(pchVersion, "STEAMSCREENSHOTS_INTERFACE_VERSION001")) {
        return (ISteamScreenshots *)(void *)(ISteamScreenshots *)steam_screenshots;
    } else if (!steam_interface_version_matches(pchVersion, STEAMSCREENSHOTS_INTERFACE_VERSION)) {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_screenshots;
}


// Deprecated. Applications should use SteamAPI_RunCallbacks() or SteamGameServer_RunCallbacks() instead.
void Steam_Client::RunFrame()
{
    PRINT_DEBUG("Steam_Client::RunFrame\n");
}

// returns the number of IPC calls made since the last time this function was called
// Used for perf debugging so you can understand how many IPC calls your game makes per frame
// Every IPC call is at minimum a thread context switch if not a process one so you want to rate
// control how often you do them.
uint32 Steam_Client::GetIPCCallCount()
{
    PRINT_DEBUG("Steam_Client::GetIPCCallCount\n");
    return steam_utils->GetIPCCallCount();
}

// API warning handling
// 'int' is the severity; 0 for msg, 1 for warning
// 'const char *' is the text of the message
// callbacks will occur directly after the API function is called that generated the warning or message.
void Steam_Client::SetWarningMessageHook( SteamAPIWarningMessageHook_t pFunction )
{
    PRINT_DEBUG("Steam_Client::SetWarningMessageHook\n");
}

// Trigger global shutdown for the DLL
bool Steam_Client::BShutdownIfAllPipesClosed()
{
    PRINT_DEBUG("BShutdownIfAllPipesClosed\n");
    if (!steam_pipes.size()) {
        bool joinable = background_keepalive.joinable();
        if (joinable) {
            kill_background_thread_mutex.lock();
            kill_background_thread = true;
            kill_background_thread_mutex.unlock();
            kill_background_thread_cv.notify_one();
        }

        steam_controller->Shutdown();
#ifdef EMU_OVERLAY
    if(!settings_client->disable_overlay)
        steam_overlay->UnSetupOverlay();
#endif

        if (joinable) {
            background_keepalive.join();
        }

        PRINT_DEBUG("all pipes closed\n");
        return true;
    }

    return false;
}

// Expose HTTP interface
ISteamHTTP *Steam_Client::GetISteamHTTP( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamHTTP %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamuser) return NULL;
    Steam_HTTP *steam_http_temp;

    if (steam_pipes[hSteamPipe] == Steam_Pipe::SERVER) {
        steam_http_temp = steam_gameserver_http;
    } else {
        steam_http_temp = steam_http;
    }

    if (steam_interface_version_matches(pchVersion, "STEAMHTTP_INTERFACE_VERSION001")) {
        return (ISteamHTTP *)(void *)(ISteamHTTP001 *)steam_http_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMHTTP_INTERFACE_VERSION002")) {
        return (ISteamHTTP *)(void *)(ISteamHTTP002 *)steam_http_temp;
    } else if (steam_interface_version_matches(pchVersion, STEAMHTTP_INTERFACE_VERSION)) {
        return (ISteamHTTP *)(void *)(ISteamHTTP *)steam_http_temp;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_http_temp;
}

// Deprecated - the ISteamUnifiedMessages interface is no longer intended for public consumption.
void *Steam_Client::DEPRECATED_GetISteamUnifiedMessages( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) 
{
    PRINT_DEBUG("DEPRECATED_GetISteamUnifiedMessages %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamuser) return NULL;
    if (!steam_interface_version_matches(pchVersion, STEAMUNIFIEDMESSAGES_INTERFACE_VERSION)) {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return (void *)(ISteamUnifiedMessages *)steam_unified_messages;
}

ISteamUnifiedMessages *Steam_Client::GetISteamUnifiedMessages( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamUnifiedMessages %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamuser) return NULL;
    if (!steam_interface_version_matches(pchVersion, STEAMUNIFIEDMESSAGES_INTERFACE_VERSION)) {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_unified_messages;
}

// Exposes the ISteamController interface
ISteamController *Steam_Client::GetISteamController( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamController %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;

    if (steam_interface_version_matches(pchVersion, "STEAMCONTROLLER_INTERFACE_VERSION")) {
        return (ISteamController *)(void *)(ISteamController001 *)steam_controller;
    } else if (steam_interface_version_matches(pchVersion, "STEAMCONTROLLER_INTERFACE_VERSION_002") ||
               steam_interface_version_matches(pchVersion, "SteamController002")) {
        // The legacy v002 spec puts TriggerHapticPulse at slot 4, while
        // ISteamController003 puts ShowBindingPanel there.
        PRINT_DEBUG("SteamController002 is unavailable: slot ordering differs from local v003; returning NULL\n");
        return NULL;
    } else if (steam_interface_version_matches(pchVersion, "SteamController003")) {
        return (ISteamController *)(void *)(ISteamController003 *)steam_controller;
    } else if (steam_interface_version_matches(pchVersion, "SteamController004")) {
        return (ISteamController *)(void *)(ISteamController004 *)steam_controller;
    } else if (steam_interface_version_matches(pchVersion, "SteamController005")) {
        return (ISteamController *)(void *)(ISteamController005 *)steam_controller;
    } else if (steam_interface_version_matches(pchVersion, "SteamController006")) {
        return (ISteamController *)(void *)(ISteamController006 *)steam_controller;
    } else if (steam_interface_version_matches(pchVersion, "SteamController007")) {
        return (ISteamController *)(void *)(ISteamController007 *)steam_controller;
    } else if (steam_interface_version_matches(pchVersion, STEAMCONTROLLER_INTERFACE_VERSION)) {
        return (ISteamController *)(void *)(ISteamController *)steam_controller;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_controller;
}

// Exposes the ISteamUGC interface
ISteamUGC *Steam_Client::GetISteamUGC( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamUGC %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;
    Steam_UGC *steam_ugc_temp;

    if (steam_pipes[hSteamPipe] == Steam_Pipe::SERVER) {
        steam_ugc_temp = steam_gameserver_ugc;
    } else {
        steam_ugc_temp = steam_ugc;
    }

    if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION")) {
        //Is this actually a valid interface version?
        return (ISteamUGC *)(void *)(ISteamUGC001 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION001")) {
        return (ISteamUGC *)(void *)(ISteamUGC001 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION002")) {
        return (ISteamUGC *)(void *)(ISteamUGC002 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION003")) {
        return (ISteamUGC *)(void *)(ISteamUGC003 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION004")) {
        return (ISteamUGC *)(void *)(ISteamUGC004 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION005")) {
        return (ISteamUGC *)(void *)(ISteamUGC005 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION006")) {
        return (ISteamUGC *)(void *)(ISteamUGC006 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION007")) {
        return (ISteamUGC *)(void *)(ISteamUGC007 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION008")) {
        return (ISteamUGC *)(void *)(ISteamUGC008 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION009")) {
        return (ISteamUGC *)(void *)(ISteamUGC009 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION010")) {
        return (ISteamUGC *)(void *)(ISteamUGC010 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION011")) {
        return (ISteamUGC *)(void *)legacy_ugc_011;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION012")) {
        return (ISteamUGC *)(void *)(ISteamUGC012 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION013")) {
        return (ISteamUGC *)(void *)(ISteamUGC013 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION014")) {
        return (ISteamUGC *)(void *)(ISteamUGC014 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION015")) {
        return (ISteamUGC *)(void *)(ISteamUGC015 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION016")) {
        return (ISteamUGC *)(void *)(ISteamUGC016 *)steam_ugc_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION018")) {
        // v018 differs from v017 at slot 48 (SetItemTags adds bAllowAdminTags); use ABI-correct adapter.
        return (ISteamUGC *)(void *)legacy_ugc_018;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION019")) {
        return (ISteamUGC *)(void *)legacy_ugc_019;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION020")) {
        return (ISteamUGC *)(void *)legacy_ugc_020;
    } else if (steam_interface_version_matches(pchVersion, "STEAMUGC_INTERFACE_VERSION021")) {
        return (ISteamUGC *)(void *)legacy_ugc_021;
    } else if (steam_interface_version_matches(pchVersion, STEAMUGC_INTERFACE_VERSION)) {
        return (ISteamUGC *)(void *)(ISteamUGC *)steam_ugc_temp;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_ugc_temp;
}

// returns app list interface, only available on specially registered apps
ISteamAppList *Steam_Client::GetISteamAppList( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamAppList %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;
    if (!steam_interface_version_matches(pchVersion, STEAMAPPLIST_INTERFACE_VERSION)) {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_applist;
}

// Music Player
ISteamMusic *Steam_Client::GetISteamMusic( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamMusic %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamuser) return NULL;
    if (!steam_interface_version_matches(pchVersion, STEAMMUSIC_INTERFACE_VERSION)) {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_music;
}

// Music Player Remote
ISteamMusicRemote *Steam_Client::GetISteamMusicRemote(HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion)
{
    PRINT_DEBUG("GetISteamMusicRemote %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamuser) return NULL;
    if (!steam_interface_version_matches(pchVersion, STEAMMUSICREMOTE_INTERFACE_VERSION)) {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_musicremote;
}

// html page display
ISteamHTMLSurface *Steam_Client::GetISteamHTMLSurface(HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion)
{
    PRINT_DEBUG("GetISteamHTMLSurface %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamuser) return NULL;

    if (steam_interface_version_matches(pchVersion, "STEAMHTMLSURFACE_INTERFACE_VERSION_001")) {
        return (ISteamHTMLSurface *)(void *)(ISteamHTMLSurface001 *)steam_HTMLsurface;
    } else if (steam_interface_version_matches(pchVersion, "STEAMHTMLSURFACE_INTERFACE_VERSION_002")) {
        return (ISteamHTMLSurface *)(void *)(ISteamHTMLSurface002 *)steam_HTMLsurface;
    } else if (steam_interface_version_matches(pchVersion, "STEAMHTMLSURFACE_INTERFACE_VERSION_003")) {
        return (ISteamHTMLSurface *)(void *)(ISteamHTMLSurface003 *)steam_HTMLsurface;
    } else if (steam_interface_version_matches(pchVersion, "STEAMHTMLSURFACE_INTERFACE_VERSION_004")) {
        return (ISteamHTMLSurface *)(void *)(ISteamHTMLSurface004 *)steam_HTMLsurface;
    } else if (steam_interface_version_matches(pchVersion, STEAMHTMLSURFACE_INTERFACE_VERSION)) {
        return (ISteamHTMLSurface *)(void *)(ISteamHTMLSurface *)steam_HTMLsurface;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_HTMLsurface;
}

// Helper functions for internal Steam usage
void Steam_Client::DEPRECATED_Set_SteamAPI_CPostAPIResultInProcess( void (*)() )
{
    PRINT_DEBUG("DEPRECATED_Set_SteamAPI_CPostAPIResultInProcess\n");
}

void Steam_Client::DEPRECATED_Remove_SteamAPI_CPostAPIResultInProcess( void (*)() )
{
    PRINT_DEBUG("DEPRECATED_Remove_SteamAPI_CPostAPIResultInProcess\n");
}

void Steam_Client::Set_SteamAPI_CCheckCallbackRegisteredInProcess( SteamAPI_CheckCallbackRegistered_t func )
{
    PRINT_DEBUG("Set_SteamAPI_CCheckCallbackRegisteredInProcess\n");
}

void Steam_Client::Set_SteamAPI_CPostAPIResultInProcess( SteamAPI_PostAPIResultInProcess_t func )
{
    PRINT_DEBUG("Set_SteamAPI_CPostAPIResultInProcess\n");
}

void Steam_Client::Remove_SteamAPI_CPostAPIResultInProcess( SteamAPI_PostAPIResultInProcess_t func )
{
    PRINT_DEBUG("Remove_SteamAPI_CPostAPIResultInProcess\n");
}

// inventory
ISteamInventory *Steam_Client::GetISteamInventory( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamInventory %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamuser) return NULL;
    Steam_Inventory *steam_inventory_temp;
    Settings *settings_temp;
    SteamCallBacks *callbacks_temp;
    SteamCallResults *callback_results_temp;

    if (steam_pipes[hSteamPipe] == Steam_Pipe::SERVER) {
        steam_inventory_temp = steam_gameserver_inventory;
    } else {
        steam_inventory_temp = steam_inventory;
    }

    if (steam_interface_version_matches(pchVersion, "STEAMINVENTORY_INTERFACE_V001")) {
        return (ISteamInventory *)(void *)(ISteamInventory001 *)steam_inventory_temp;
    } else if (steam_interface_version_matches(pchVersion, "STEAMINVENTORY_INTERFACE_V002")) {
        return (ISteamInventory *)(void *)(ISteamInventory002 *)steam_inventory_temp;
    } else if (steam_interface_version_matches(pchVersion, STEAMINVENTORY_INTERFACE_VERSION)) {
        return (ISteamInventory *)(void *)(ISteamInventory *)steam_inventory_temp;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_inventory_temp;
}

// Video
ISteamVideo *Steam_Client::GetISteamVideo( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamVideo %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamuser) return NULL;
    // All four SteamVideoV007 slots match the local ISteamVideo v002 layout.
    if (steam_interface_version_matches(pchVersion, "STEAMVIDEO_INTERFACE_V007")) {
        return (ISteamVideo *)(void *)(ISteamVideo *)steam_video;
    } else if (!steam_interface_version_matches(pchVersion, STEAMVIDEO_INTERFACE_VERSION)) {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_video;
}

// Parental controls
ISteamParentalSettings *Steam_Client::GetISteamParentalSettings( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamParentalSettings %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamuser) return NULL;
    if (!steam_interface_version_matches(pchVersion, STEAMPARENTALSETTINGS_INTERFACE_VERSION)) {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_parental;
}

// Timeline (SKYNET specs STEAMTIMELINE_INTERFACE_V001..V004)
// ABI-correct adapters derived from skynet specs (no vendored SDK header existed; we generated minimal ones).
void *Steam_Client::GetISteamTimeline( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamTimeline %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;

    if (steam_interface_version_matches(pchVersion, "STEAMTIMELINE_INTERFACE_V001")) {
        return (void *)legacy_timeline_001;
    } else if (steam_interface_version_matches(pchVersion, "STEAMTIMELINE_INTERFACE_V002")) {
        return (void *)legacy_timeline_002;
    } else if (steam_interface_version_matches(pchVersion, "STEAMTIMELINE_INTERFACE_V003")) {
        return (void *)legacy_timeline_003;
    } else if (steam_interface_version_matches(pchVersion, "STEAMTIMELINE_INTERFACE_V004")) {
        return (void *)legacy_timeline_004;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }
}

ISteamMasterServerUpdater *Steam_Client::GetISteamMasterServerUpdater( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamMasterServerUpdater %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;
    if (!steam_interface_version_matches(pchVersion, STEAMMASTERSERVERUPDATER_INTERFACE_VERSION)) {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }
    return steam_masterserver_updater;
}

ISteamContentServer *Steam_Client::GetISteamContentServer( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamContentServer %s\n", pchVersion ? pchVersion : "(null)");
    // The SDK only forward-declares ISteamContentServer, so no safe vtable exists here.
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;
    return NULL;
}

// game search
ISteamGameSearch *Steam_Client::GetISteamGameSearch( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamGameSearch %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamuser) return NULL;
    if (!steam_interface_version_matches(pchVersion, "SteamMatchGameSearch001")) {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_game_search;
}

// Exposes the Steam Input interface for controller support
ISteamInput *Steam_Client::GetISteamInput( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamInput %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;

    if (steam_interface_version_matches(pchVersion, "SteamInput001")) {
        return (ISteamInput *)(void *)(ISteamInput001 *)steam_controller;
    } else if (steam_interface_version_matches(pchVersion, "SteamInput002")) {
        return (ISteamInput *)(void *)(ISteamInput002 *)steam_controller;
    } else if (steam_interface_version_matches(pchVersion, "SteamInput005")) {
        return (ISteamInput *)(void *)(ISteamInput005 *)steam_controller;
    } else if (steam_interface_version_matches(pchVersion, "SteamInput007")) { // All 48 slots match the local ISteamInput v006 layout.
        return (ISteamInput *)(void *)(ISteamInput *)steam_controller;
    } else if (steam_interface_version_matches(pchVersion, STEAMINPUT_INTERFACE_VERSION)) {
        return (ISteamInput *)(void *)(ISteamInput *)steam_controller;
    } else {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_controller;
}

// Steam Parties interface
ISteamParties *Steam_Client::GetISteamParties( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamParties %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;
    if (!steam_interface_version_matches(pchVersion, "SteamParties002")) {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_parties;
}

ISteamRemotePlay *Steam_Client::GetISteamRemotePlay( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion )
{
    PRINT_DEBUG("GetISteamRemotePlay %s\n", pchVersion ? pchVersion : "(null)");
    if (!pchVersion || !steam_pipes.count(hSteamPipe) || !hSteamUser) return NULL;

    // Later RemotePlay versions reorder/add slots; use ABI-correct adapters.
    if (steam_interface_version_matches(pchVersion, "STEAMREMOTEPLAY_INTERFACE_VERSION002")) {
        return (ISteamRemotePlay *)(void *)legacy_remoteplay_002;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTEPLAY_INTERFACE_VERSION003")) {
        return (ISteamRemotePlay *)(void *)legacy_remoteplay_003;
    } else if (steam_interface_version_matches(pchVersion, "STEAMREMOTEPLAY_INTERFACE_VERSION004")) {
        return (ISteamRemotePlay *)(void *)legacy_remoteplay_004;
    } else if (!steam_interface_version_matches(pchVersion, STEAMREMOTEPLAY_INTERFACE_VERSION)) {
        PRINT_DEBUG("Unsupported interface version %s; returning NULL\n", pchVersion ? pchVersion : "(null)");
        return NULL;
    }

    return steam_remoteplay;
}

void Steam_Client::RegisterCallback( class CCallbackBase *pCallback, int iCallback)
{
    int base_callback = (iCallback / 100) * 100;
    int callback_id = iCallback % 100;
    bool isGameServer = CCallbackMgr::isServer(pCallback);
    PRINT_DEBUG("isGameServer %u\n", isGameServer);

    switch (base_callback) {
        case k_iSteamUserCallbacks:
            PRINT_DEBUG("k_iSteamUserCallbacks %i\n", callback_id);
            break;

        case k_iSteamGameServerCallbacks:
            PRINT_DEBUG("k_iSteamGameServerCallbacks %i\n", callback_id);
            break;

        case k_iSteamFriendsCallbacks:
            PRINT_DEBUG("k_iSteamFriendsCallbacks %i\n", callback_id);
            break;

        case k_iSteamBillingCallbacks:
            PRINT_DEBUG("k_iSteamBillingCallbacks %i\n", callback_id);
            break;

        case k_iSteamMatchmakingCallbacks:
            PRINT_DEBUG("k_iSteamMatchmakingCallbacks %i\n", callback_id);
            break;

        case k_iSteamContentServerCallbacks:
            PRINT_DEBUG("k_iSteamContentServerCallbacks %i\n", callback_id);
            break;

        case k_iSteamUtilsCallbacks:
            PRINT_DEBUG("k_iSteamUtilsCallbacks %i\n", callback_id);
            break;

        case k_iClientFriendsCallbacks:
            PRINT_DEBUG("k_iClientFriendsCallbacks %i\n", callback_id);
            break;

        case k_iClientUserCallbacks:
            PRINT_DEBUG("k_iClientUserCallbacks %i\n", callback_id);
            break;

        case k_iSteamAppsCallbacks:
            PRINT_DEBUG("k_iSteamAppsCallbacks %i\n", callback_id);
            break;

        case k_iSteamUserStatsCallbacks:
            PRINT_DEBUG("k_iSteamUserStatsCallbacks %i\n", callback_id);
            break;

        case k_iSteamNetworkingCallbacks:
            PRINT_DEBUG("k_iSteamNetworkingCallbacks %i\n", callback_id);
            break;

        case k_iClientRemoteStorageCallbacks:
            PRINT_DEBUG("k_iClientRemoteStorageCallbacks %i\n", callback_id);
            break;

        case k_iClientDepotBuilderCallbacks:
            PRINT_DEBUG("k_iClientDepotBuilderCallbacks %i\n", callback_id);
            break;

        case k_iSteamGameServerItemsCallbacks:
            PRINT_DEBUG("k_iSteamGameServerItemsCallbacks %i\n", callback_id);
            break;

        case k_iClientUtilsCallbacks:
            PRINT_DEBUG("k_iClientUtilsCallbacks %i\n", callback_id);
            break;

        case k_iSteamGameCoordinatorCallbacks:
            PRINT_DEBUG("k_iSteamGameCoordinatorCallbacks %i\n", callback_id);
            break;

        case k_iSteamGameServerStatsCallbacks:
            PRINT_DEBUG("k_iSteamGameServerStatsCallbacks %i\n", callback_id);
            break;

        case k_iSteam2AsyncCallbacks:
            PRINT_DEBUG("k_iSteam2AsyncCallbacks %i\n", callback_id);
            break;

        case k_iSteamGameStatsCallbacks:
            PRINT_DEBUG("k_iSteamGameStatsCallbacks %i\n", callback_id);
            break;

        case k_iClientHTTPCallbacks:
            PRINT_DEBUG("k_iClientHTTPCallbacks %i\n", callback_id);
            break;

        case k_iClientScreenshotsCallbacks:
            PRINT_DEBUG("k_iClientScreenshotsCallbacks %i\n", callback_id);
            break;

        case k_iSteamScreenshotsCallbacks:
            PRINT_DEBUG("k_iSteamScreenshotsCallbacks %i\n", callback_id);
            break;

        case k_iClientAudioCallbacks:
            PRINT_DEBUG("k_iClientAudioCallbacks %i\n", callback_id);
            break;

        case k_iClientUnifiedMessagesCallbacks:
            PRINT_DEBUG("k_iClientUnifiedMessagesCallbacks %i\n", callback_id);
            break;

        case k_iSteamStreamLauncherCallbacks:
            PRINT_DEBUG("k_iSteamStreamLauncherCallbacks %i\n", callback_id);
            break;

        case k_iClientControllerCallbacks:
            PRINT_DEBUG("k_iClientControllerCallbacks %i\n", callback_id);
            break;

        case k_iSteamControllerCallbacks:
            PRINT_DEBUG("k_iSteamControllerCallbacks %i\n", callback_id);
            break;

        case k_iClientParentalSettingsCallbacks:
            PRINT_DEBUG("k_iClientParentalSettingsCallbacks %i\n", callback_id);
            break;

        case k_iClientDeviceAuthCallbacks:
            PRINT_DEBUG("k_iClientDeviceAuthCallbacks %i\n", callback_id);
            break;

        case k_iClientNetworkDeviceManagerCallbacks:
            PRINT_DEBUG("k_iClientNetworkDeviceManagerCallbacks %i\n", callback_id);
            break;

        case k_iClientMusicCallbacks:
            PRINT_DEBUG("k_iClientMusicCallbacks %i\n", callback_id);
            break;

        case k_iClientRemoteClientManagerCallbacks:
            PRINT_DEBUG("k_iClientRemoteClientManagerCallbacks %i\n", callback_id);
            break;

        case k_iClientUGCCallbacks:
            PRINT_DEBUG("k_iClientUGCCallbacks %i\n", callback_id);
            break;

        case k_iSteamStreamClientCallbacks:
            PRINT_DEBUG("k_iSteamStreamClientCallbacks %i\n", callback_id);
            break;

        case k_IClientProductBuilderCallbacks:
            PRINT_DEBUG("k_IClientProductBuilderCallbacks %i\n", callback_id);
            break;

        case k_iClientShortcutsCallbacks:
            PRINT_DEBUG("k_iClientShortcutsCallbacks %i\n", callback_id);
            break;

        case k_iClientRemoteControlManagerCallbacks:
            PRINT_DEBUG("k_iClientRemoteControlManagerCallbacks %i\n", callback_id);
            break;

        case k_iSteamAppListCallbacks:
            PRINT_DEBUG("k_iSteamAppListCallbacks %i\n", callback_id);
            break;

        case k_iSteamMusicCallbacks:
            PRINT_DEBUG("k_iSteamMusicCallbacks %i\n", callback_id);
            break;

        case k_iSteamMusicRemoteCallbacks:
            PRINT_DEBUG("k_iSteamMusicRemoteCallbacks %i\n", callback_id);
            break;

        case k_iClientVRCallbacks:
            PRINT_DEBUG("k_iClientVRCallbacks %i\n", callback_id);
            break;

        case k_iClientGameNotificationCallbacks:
            PRINT_DEBUG("k_iClientGameNotificationCallbacks %i\n", callback_id);
            break;
 
        case k_iSteamGameNotificationCallbacks:
            PRINT_DEBUG("k_iSteamGameNotificationCallbacks %i\n", callback_id);
            break;
 
        case k_iSteamHTMLSurfaceCallbacks:
            PRINT_DEBUG("k_iSteamHTMLSurfaceCallbacks %i\n", callback_id);
            break;

        case k_iClientVideoCallbacks:
            PRINT_DEBUG("k_iClientVideoCallbacks %i\n", callback_id);
            break;

        case k_iClientInventoryCallbacks:
            PRINT_DEBUG("k_iClientInventoryCallbacks %i\n", callback_id);
            break;

        case k_iClientBluetoothManagerCallbacks:
            PRINT_DEBUG("k_iClientBluetoothManagerCallbacks %i\n", callback_id);
            break;

        case k_iClientSharedConnectionCallbacks:
            PRINT_DEBUG("k_iClientSharedConnectionCallbacks %i\n", callback_id);
            break;

        case k_ISteamParentalSettingsCallbacks:
            PRINT_DEBUG("k_ISteamParentalSettingsCallbacks %i\n", callback_id);
            break;

        case k_iClientShaderCallbacks:
            PRINT_DEBUG("k_iClientShaderCallbacks %i\n", callback_id);
            break;
        
        default:
            PRINT_DEBUG("Unknown callback base %i\n", base_callback);
    };

    if (isGameServer) {
        callbacks_server->addCallBack(iCallback, pCallback);
    } else {
        callbacks_client->addCallBack(iCallback, pCallback);
    }
}

void Steam_Client::UnregisterCallback( class CCallbackBase *pCallback)
{
    int iCallback = pCallback->GetICallback();
    int base_callback = (iCallback / 100) * 100;
    int callback_id = iCallback % 100;
    bool isGameServer = CCallbackMgr::isServer(pCallback);
    PRINT_DEBUG("isGameServer %u\n", isGameServer);

    switch (base_callback) {
        case k_iSteamUserCallbacks:
            PRINT_DEBUG("k_iSteamUserCallbacks %i\n", callback_id);
            break;

        case k_iSteamGameServerCallbacks:
            PRINT_DEBUG("k_iSteamGameServerCallbacks %i\n", callback_id);
            break;

        case k_iSteamFriendsCallbacks:
            PRINT_DEBUG("k_iSteamFriendsCallbacks %i\n", callback_id);
            break;

        case k_iSteamBillingCallbacks:
            PRINT_DEBUG("k_iSteamBillingCallbacks %i\n", callback_id);
            break;

        case k_iSteamMatchmakingCallbacks:
            PRINT_DEBUG("k_iSteamMatchmakingCallbacks %i\n", callback_id);
            break;

        case k_iSteamContentServerCallbacks:
            PRINT_DEBUG("k_iSteamContentServerCallbacks %i\n", callback_id);
            break;

        case k_iSteamUtilsCallbacks:
            PRINT_DEBUG("k_iSteamUtilsCallbacks %i\n", callback_id);
            break;

        case k_iClientFriendsCallbacks:
            PRINT_DEBUG("k_iClientFriendsCallbacks %i\n", callback_id);
            break;

        case k_iClientUserCallbacks:
            PRINT_DEBUG("k_iClientUserCallbacks %i\n", callback_id);
            break;

        case k_iSteamAppsCallbacks:
            PRINT_DEBUG("k_iSteamAppsCallbacks %i\n", callback_id);
            break;

        case k_iSteamUserStatsCallbacks:
            PRINT_DEBUG("k_iSteamUserStatsCallbacks %i\n", callback_id);
            break;

        case k_iSteamNetworkingCallbacks:
            PRINT_DEBUG("k_iSteamNetworkingCallbacks %i\n", callback_id);
            break;

        case k_iClientRemoteStorageCallbacks:
            PRINT_DEBUG("k_iClientRemoteStorageCallbacks %i\n", callback_id);
            break;

        case k_iClientDepotBuilderCallbacks:
            PRINT_DEBUG("k_iClientDepotBuilderCallbacks %i\n", callback_id);
            break;

        case k_iSteamGameServerItemsCallbacks:
            PRINT_DEBUG("k_iSteamGameServerItemsCallbacks %i\n", callback_id);
            break;

        case k_iClientUtilsCallbacks:
            PRINT_DEBUG("k_iClientUtilsCallbacks %i\n", callback_id);
            break;

        case k_iSteamGameCoordinatorCallbacks:
            PRINT_DEBUG("k_iSteamGameCoordinatorCallbacks %i\n", callback_id);
            break;

        case k_iSteamGameServerStatsCallbacks:
            PRINT_DEBUG("k_iSteamGameServerStatsCallbacks %i\n", callback_id);
            break;

        case k_iSteam2AsyncCallbacks:
            PRINT_DEBUG("k_iSteam2AsyncCallbacks %i\n", callback_id);
            break;

        case k_iSteamGameStatsCallbacks:
            PRINT_DEBUG("k_iSteamGameStatsCallbacks %i\n", callback_id);
            break;

        case k_iClientHTTPCallbacks:
            PRINT_DEBUG("k_iClientHTTPCallbacks %i\n", callback_id);
            break;

        case k_iClientScreenshotsCallbacks:
            PRINT_DEBUG("k_iClientScreenshotsCallbacks %i\n", callback_id);
            break;

        case k_iSteamScreenshotsCallbacks:
            PRINT_DEBUG("k_iSteamScreenshotsCallbacks %i\n", callback_id);
            break;

        case k_iClientAudioCallbacks:
            PRINT_DEBUG("k_iClientAudioCallbacks %i\n", callback_id);
            break;

        case k_iClientUnifiedMessagesCallbacks:
            PRINT_DEBUG("k_iClientUnifiedMessagesCallbacks %i\n", callback_id);
            break;

        case k_iSteamStreamLauncherCallbacks:
            PRINT_DEBUG("k_iSteamStreamLauncherCallbacks %i\n", callback_id);
            break;

        case k_iClientControllerCallbacks:
            PRINT_DEBUG("k_iClientControllerCallbacks %i\n", callback_id);
            break;

        case k_iSteamControllerCallbacks:
            PRINT_DEBUG("k_iSteamControllerCallbacks %i\n", callback_id);
            break;

        case k_iClientParentalSettingsCallbacks:
            PRINT_DEBUG("k_iClientParentalSettingsCallbacks %i\n", callback_id);
            break;

        case k_iClientDeviceAuthCallbacks:
            PRINT_DEBUG("k_iClientDeviceAuthCallbacks %i\n", callback_id);
            break;

        case k_iClientNetworkDeviceManagerCallbacks:
            PRINT_DEBUG("k_iClientNetworkDeviceManagerCallbacks %i\n", callback_id);
            break;

        case k_iClientMusicCallbacks:
            PRINT_DEBUG("k_iClientMusicCallbacks %i\n", callback_id);
            break;

        case k_iClientRemoteClientManagerCallbacks:
            PRINT_DEBUG("k_iClientRemoteClientManagerCallbacks %i\n", callback_id);
            break;

        case k_iClientUGCCallbacks:
            PRINT_DEBUG("k_iClientUGCCallbacks %i\n", callback_id);
            break;

        case k_iSteamStreamClientCallbacks:
            PRINT_DEBUG("k_iSteamStreamClientCallbacks %i\n", callback_id);
            break;

        case k_IClientProductBuilderCallbacks:
            PRINT_DEBUG("k_IClientProductBuilderCallbacks %i\n", callback_id);
            break;

        case k_iClientShortcutsCallbacks:
            PRINT_DEBUG("k_iClientShortcutsCallbacks %i\n", callback_id);
            break;

        case k_iClientRemoteControlManagerCallbacks:
            PRINT_DEBUG("k_iClientRemoteControlManagerCallbacks %i\n", callback_id);
            break;

        case k_iSteamAppListCallbacks:
            PRINT_DEBUG("k_iSteamAppListCallbacks %i\n", callback_id);
            break;

        case k_iSteamMusicCallbacks:
            PRINT_DEBUG("k_iSteamMusicCallbacks %i\n", callback_id);
            break;

        case k_iSteamMusicRemoteCallbacks:
            PRINT_DEBUG("k_iSteamMusicRemoteCallbacks %i\n", callback_id);
            break;

        case k_iClientVRCallbacks:
            PRINT_DEBUG("k_iClientVRCallbacks %i\n", callback_id);
            break;

        case k_iClientGameNotificationCallbacks:
            PRINT_DEBUG("k_iClientGameNotificationCallbacks %i\n", callback_id);
            break;
 
        case k_iSteamGameNotificationCallbacks:
            PRINT_DEBUG("k_iSteamGameNotificationCallbacks %i\n", callback_id);
            break;
 
        case k_iSteamHTMLSurfaceCallbacks:
            PRINT_DEBUG("k_iSteamHTMLSurfaceCallbacks %i\n", callback_id);
            break;

        case k_iClientVideoCallbacks:
            PRINT_DEBUG("k_iClientVideoCallbacks %i\n", callback_id);
            break;

        case k_iClientInventoryCallbacks:
            PRINT_DEBUG("k_iClientInventoryCallbacks %i\n", callback_id);
            break;

        case k_iClientBluetoothManagerCallbacks:
            PRINT_DEBUG("k_iClientBluetoothManagerCallbacks %i\n", callback_id);
            break;

        case k_iClientSharedConnectionCallbacks:
            PRINT_DEBUG("k_iClientSharedConnectionCallbacks %i\n", callback_id);
            break;

        case k_ISteamParentalSettingsCallbacks:
            PRINT_DEBUG("k_ISteamParentalSettingsCallbacks %i\n", callback_id);
            break;

        case k_iClientShaderCallbacks:
            PRINT_DEBUG("k_iClientShaderCallbacks %i\n", callback_id);
            break;
        
        default:
            PRINT_DEBUG("Unknown callback base %i\n", base_callback);
    };

    if (isGameServer) {
        callbacks_server->rmCallBack(iCallback, pCallback);
    } else {
        callbacks_client->rmCallBack(iCallback, pCallback);
    }
}

void Steam_Client::RegisterCallResult( class CCallbackBase *pCallback, SteamAPICall_t hAPICall)
{
    PRINT_DEBUG("Steam_Client::RegisterCallResult %llu %i\n", hAPICall, pCallback->GetICallback());
    std::lock_guard<std::recursive_mutex> lock(global_mutex);
    callback_results_client->addCallBack(hAPICall, pCallback);
    callback_results_server->addCallBack(hAPICall, pCallback);
    
}

void Steam_Client::UnregisterCallResult( class CCallbackBase *pCallback, SteamAPICall_t hAPICall)
{
    PRINT_DEBUG("Steam_Client::UnregisterCallResult %llu %i\n", hAPICall, pCallback->GetICallback());
    std::lock_guard<std::recursive_mutex> lock(global_mutex);
    callback_results_client->rmCallBack(hAPICall, pCallback);
    callback_results_server->rmCallBack(hAPICall, pCallback);
}

void Steam_Client::RunCallbacks(bool runClientCB, bool runGameserverCB)
{
    std::lock_guard<std::recursive_mutex> lock(global_mutex);
    if (!background_keepalive.joinable()) background_keepalive = std::thread(background_thread, this);

    network->Run();
    PRINT_DEBUG("Steam_Client::RunCallbacks steam_matchmaking_servers\n");
    steam_matchmaking_servers->RunCallbacks();
    run_every_runcb->run();

    steam_gameserver->RunCallbacks();

    if (runClientCB) {
        PRINT_DEBUG("Steam_Client::RunCallbacks callback_results_client\n");
        callback_results_client->runCallResults();
    }

    if (runGameserverCB) {
        PRINT_DEBUG("Steam_Client::RunCallbacks callback_results_server\n");
        callback_results_server->runCallResults();
    }

    PRINT_DEBUG("Steam_Client::RunCallbacks callbacks_server\n");
    callbacks_server->runCallBacks();
    PRINT_DEBUG("Steam_Client::RunCallbacks callbacks_client\n");
    callbacks_client->runCallBacks();
    last_cb_run = std::chrono::duration_cast<std::chrono::duration<unsigned long long>>(std::chrono::system_clock::now().time_since_epoch()).count();
    PRINT_DEBUG("Steam_Client::RunCallbacks done\n");
}

void Steam_Client::DestroyAllInterfaces()
{
    PRINT_DEBUG("Steam_Client::DestroyAllInterfaces\n");
}
