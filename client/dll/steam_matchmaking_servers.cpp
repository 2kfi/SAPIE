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

#include "steam_matchmaking_servers.h"


static void network_callback(void *object, Common_Message *msg)
{
    PRINT_DEBUG("steam_matchmaking_servers_callback\n");

    Steam_Matchmaking_Servers *obj = (Steam_Matchmaking_Servers *)object;
    obj->Callback(msg);
}

Steam_Matchmaking_Servers::Steam_Matchmaking_Servers(class Settings *settings, class Networking *network)
{
    this->settings = settings;
    this->network = network;
    this->network->setCallback(CALLBACK_ID_GAMESERVER, (uint64) 0, &network_callback, this);
}

static uint32_t server_list_request;

static uint32_t next_server_list_request()
{
    std::lock_guard<std::recursive_mutex> lock(global_mutex);
    uint32_t id = ++server_list_request;
    if (id == 0) id = ++server_list_request;
    return id;
}

// SAPIE server discovery is an authenticated directory query. It is deliberately
// separate from the UDP LAN cache used by RequestLANServerList.
static const char kSapieDirectoryQueryPrefix[] = "sapie.directory-query.v1:";
static const char kSapieDirectoryResultComplete[] = "sapie.directory-result.v1:complete";

static HServerListRequest request_handle(uint32_t value)
{
    return reinterpret_cast<HServerListRequest>(static_cast<uintptr_t>(value));
}

// Keep modern opaque handles outside the small integer range used by the
// legacy EMatchMakingType overloads.
static HServerListRequest modern_request_handle(uint32_t value)
{
    return request_handle(0x80000000u | (value & 0x7fffffffu));
}

HServerListRequest Steam_Matchmaking_Servers::RequestSapieServerList(
    AppId_t iApp,
    ISteamMatchmakingServerListResponse *callbacks,
    ISteamMatchmakingServerListResponse001 *old_callbacks,
    HServerListRequest handle,
    uint32_t correlation_id,
    const char *mode,
    bool supported)
{
    std::lock_guard<std::recursive_mutex> lock(global_mutex);
    Steam_Matchmaking_Request request;
    request.appid = iApp;
    request.id = handle;
    request.callbacks = callbacks;
    request.old_callbacks = old_callbacks;
    request.correlation_id = correlation_id;
    request.created = std::chrono::high_resolution_clock::now();

    if (!supported || !mode || !iApp || !correlation_id) {
        request.source = STEAM_REQUEST_UNSUPPORTED;
        request.failed = true;
        request.completed = true;
        request.result = eServerFailedToRespond;
    } else if (!strcmp(mode, "internet")) {
        request.source = STEAM_REQUEST_SAPIE_INTERNET;
        request.query_mode = mode;
    } else if (!strcmp(mode, "friends")) {
        request.source = STEAM_REQUEST_SAPIE_FRIENDS;
        request.query_mode = mode;
    } else {
        request.source = STEAM_REQUEST_UNSUPPORTED;
        request.failed = true;
        request.completed = true;
        request.result = eServerFailedToRespond;
    }

    requests.push_back(request);
    Steam_Matchmaking_Request &stored = requests.back();
    if (!stored.completed && !SendDirectoryQuery(stored)) {
        stored.failed = true;
        stored.completed = true;
        stored.result = eServerFailedToRespond;
    }
    return handle;
}

bool Steam_Matchmaking_Servers::SendDirectoryQuery(Steam_Matchmaking_Request &request)
{
    if (request.correlation_id == 0 || request.appid == 0 || request.query_mode.empty()) {
        return false;
    }

    Common_Message message;
    message.set_dest_id(request.correlation_id);
    Gameserver *query = message.mutable_gameserver();
    query->set_id(0);
    query->set_appid(request.appid);
    query->set_offline(true);
    query->set_product(std::string(kSapieDirectoryQueryPrefix) + request.query_mode);
    return network && network->send_sapie_steam(&message);
}

HServerListRequest Steam_Matchmaking_Servers::RequestInternetServerList(
    AppId_t iApp, STEAM_ARRAY_COUNT(nFilters) MatchMakingKeyValuePair_t **ppchFilters,
    uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse)
{
    PRINT_DEBUG("RequestInternetServerList (SAPIE directory)\n");
    uint32_t id = next_server_list_request();
    // Filters are not silently ignored: the first SAPIE directory revision
    // rejects filtered requests until the matching filter contract is implemented.
    return RequestSapieServerList(iApp, pRequestServersResponse, NULL,
        modern_request_handle(id), id, "internet", nFilters == 0);
}

HServerListRequest Steam_Matchmaking_Servers::RequestLANServerList(
    AppId_t iApp, ISteamMatchmakingServerListResponse *pRequestServersResponse)
{
    PRINT_DEBUG("RequestLANServerList %u\n", iApp);
    std::lock_guard<std::recursive_mutex> lock(global_mutex);
    uint32_t id = next_server_list_request();
    Steam_Matchmaking_Request request;
    request.appid = iApp;
    request.id = modern_request_handle(id);
    request.callbacks = pRequestServersResponse;
    request.source = STEAM_REQUEST_LAN;
    requests.push_back(request);
    return request.id;
}

HServerListRequest Steam_Matchmaking_Servers::RequestFriendsServerList(
    AppId_t iApp, STEAM_ARRAY_COUNT(nFilters) MatchMakingKeyValuePair_t **ppchFilters,
    uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse)
{
    PRINT_DEBUG("RequestFriendsServerList (SAPIE directory)\n");
    uint32_t id = next_server_list_request();
    return RequestSapieServerList(iApp, pRequestServersResponse, NULL,
        modern_request_handle(id), id, "friends", nFilters == 0);
}

HServerListRequest Steam_Matchmaking_Servers::RequestFavoritesServerList(
    AppId_t iApp, STEAM_ARRAY_COUNT(nFilters) MatchMakingKeyValuePair_t **ppchFilters,
    uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse)
{
    PRINT_DEBUG("RequestFavoritesServerList unsupported\n");
    uint32_t id = next_server_list_request();
    return RequestSapieServerList(iApp, pRequestServersResponse, NULL,
        modern_request_handle(id), id, NULL, false);
}

HServerListRequest Steam_Matchmaking_Servers::RequestHistoryServerList(
    AppId_t iApp, STEAM_ARRAY_COUNT(nFilters) MatchMakingKeyValuePair_t **ppchFilters,
    uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse)
{
    PRINT_DEBUG("RequestHistoryServerList unsupported\n");
    uint32_t id = next_server_list_request();
    return RequestSapieServerList(iApp, pRequestServersResponse, NULL,
        modern_request_handle(id), id, NULL, false);
}

HServerListRequest Steam_Matchmaking_Servers::RequestSpectatorServerList(
    AppId_t iApp, STEAM_ARRAY_COUNT(nFilters) MatchMakingKeyValuePair_t **ppchFilters,
    uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse)
{
    PRINT_DEBUG("RequestSpectatorServerList unsupported\n");
    uint32_t id = next_server_list_request();
    return RequestSapieServerList(iApp, pRequestServersResponse, NULL,
        modern_request_handle(id), id, NULL, false);
}

void Steam_Matchmaking_Servers::RequestOldServerList(
    AppId_t iApp, ISteamMatchmakingServerListResponse001 *pRequestServersResponse,
    EMatchMakingType type, bool supported)
{
    PRINT_DEBUG("RequestOldServerList %u type %d\n", iApp, (int)type);
    HServerListRequest handle = reinterpret_cast<HServerListRequest>(static_cast<uintptr_t>(type));
    {
        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        for (const auto &request : requests) {
            if (request.id == handle && !request.released) return;
        }
    }

    if (type == eLANServer) {
        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        Steam_Matchmaking_Request request;
        request.appid = iApp;
        request.id = handle;
        request.old_callbacks = pRequestServersResponse;
        request.source = STEAM_REQUEST_LAN;
        requests.push_back(request);
        return;
    }

    const char *mode = NULL;
    if (type == eInternetServer) mode = "internet";
    else if (type == eFriendsServer) mode = "friends";
    uint32_t correlation = 0x80000000u | (next_server_list_request() & 0x7fffffffu);
    if (correlation == 0x80000000u) correlation |= 1u;
    RequestSapieServerList(iApp, NULL, pRequestServersResponse, handle,
        correlation, mode, supported && mode != NULL);
}

void Steam_Matchmaking_Servers::RequestInternetServerList(
    AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters,
    ISteamMatchmakingServerListResponse001 *pRequestServersResponse)
{
    PRINT_DEBUG("%s old (SAPIE directory)\n", __FUNCTION__);
    RequestOldServerList(iApp, pRequestServersResponse, eInternetServer,
        nFilters == 0);
}

void Steam_Matchmaking_Servers::RequestLANServerList(
    AppId_t iApp, ISteamMatchmakingServerListResponse001 *pRequestServersResponse)
{
    PRINT_DEBUG("%s old (LAN)\n", __FUNCTION__);
    RequestOldServerList(iApp, pRequestServersResponse, eLANServer);
}

void Steam_Matchmaking_Servers::RequestFriendsServerList(
    AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters,
    ISteamMatchmakingServerListResponse001 *pRequestServersResponse)
{
    PRINT_DEBUG("%s old (SAPIE friends directory)\n", __FUNCTION__);
    RequestOldServerList(iApp, pRequestServersResponse, eFriendsServer,
        nFilters == 0);
}

void Steam_Matchmaking_Servers::RequestFavoritesServerList(
    AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters,
    ISteamMatchmakingServerListResponse001 *pRequestServersResponse)
{
    PRINT_DEBUG("%s old (unsupported)\n", __FUNCTION__);
    RequestOldServerList(iApp, pRequestServersResponse, eFavoritesServer, false);
}

void Steam_Matchmaking_Servers::RequestHistoryServerList(
    AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters,
    ISteamMatchmakingServerListResponse001 *pRequestServersResponse)
{
    PRINT_DEBUG("%s old (unsupported)\n", __FUNCTION__);
    RequestOldServerList(iApp, pRequestServersResponse, eHistoryServer, false);
}

void Steam_Matchmaking_Servers::RequestSpectatorServerList(
    AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters,
    ISteamMatchmakingServerListResponse001 *pRequestServersResponse)
{
    PRINT_DEBUG("%s old (unsupported)\n", __FUNCTION__);
    RequestOldServerList(iApp, pRequestServersResponse, eSpectatorServer, false);
}

// Releases the asynchronous request object and cancels any pending query on it if there's a pending query in progress.
// RefreshComplete callback is not posted when request is released.
void Steam_Matchmaking_Servers::ReleaseRequest( HServerListRequest hServerListRequest )
{
    PRINT_DEBUG("ReleaseRequest %p\n", hServerListRequest);
    auto g = std::begin(requests);
    while (g != std::end(requests)) {
        if (g->id == hServerListRequest) {
            //NOTE: some garbage games release the request before getting server details from it.
            //     g = requests.erase(g);
            // } else {
            //TODO: eventually delete the released request.
            g->cancelled = true;
            g->released = true;
        }

        ++g;
    }
}


/* the filter operation codes that go in the key part of MatchMakingKeyValuePair_t should be one of these:

    "map"
        - Server passes the filter if the server is playing the specified map.
    "gamedataand"
        - Server passes the filter if the server's game data (ISteamGameServer::SetGameData) contains all of the
        specified strings.  The value field is a comma-delimited list of strings to match.
    "gamedataor"
        - Server passes the filter if the server's game data (ISteamGameServer::SetGameData) contains at least one of the
        specified strings.  The value field is a comma-delimited list of strings to match.
    "gamedatanor"
        - Server passes the filter if the server's game data (ISteamGameServer::SetGameData) does not contain any
        of the specified strings.  The value field is a comma-delimited list of strings to check.
    "gametagsand"
        - Server passes the filter if the server's game tags (ISteamGameServer::SetGameTags) contains all
        of the specified strings.  The value field is a comma-delimited list of strings to check.
    "gametagsnor"
        - Server passes the filter if the server's game tags (ISteamGameServer::SetGameTags) does not contain any
        of the specified strings.  The value field is a comma-delimited list of strings to check.
    "and" (x1 && x2 && ... && xn)
    "or" (x1 || x2 || ... || xn)
    "nand" !(x1 && x2 && ... && xn)
    "nor" !(x1 || x2 || ... || xn)
        - Performs Boolean operation on the following filters.  The operand to this filter specifies
        the "size" of the Boolean inputs to the operation, in Key/value pairs.  (The keyvalue
        pairs must immediately follow, i.e. this is a prefix logical operator notation.)
        In the simplest case where Boolean expressions are not nested, this is simply
        the number of operands.

        For example, to match servers on a particular map or with a particular tag, would would
        use these filters.

            ( server.map == "cp_dustbowl" || server.gametags.contains("payload") )
            "or", "2"
            "map", "cp_dustbowl"
            "gametagsand", "payload"

        If logical inputs are nested, then the operand specifies the size of the entire
        "length" of its operands, not the number of immediate children.

            ( server.map == "cp_dustbowl" || ( server.gametags.contains("payload") && !server.gametags.contains("payloadrace") ) )
            "or", "4"
            "map", "cp_dustbowl"
            "and", "2"
            "gametagsand", "payload"
            "gametagsnor", "payloadrace"

        Unary NOT can be achieved using either "nand" or "nor" with a single operand.

    "addr"
        - Server passes the filter if the server's query address matches the specified IP or IP:port.
    "gameaddr"
        - Server passes the filter if the server's game address matches the specified IP or IP:port.

    The following filter operations ignore the "value" part of MatchMakingKeyValuePair_t

    "dedicated"
        - Server passes the filter if it passed true to SetDedicatedServer.
    "secure"
        - Server passes the filter if the server is VAC-enabled.
    "notfull"
        - Server passes the filter if the player count is less than the reported max player count.
    "hasplayers"
        - Server passes the filter if the player count is greater than zero.
    "noplayers"
        - Server passes the filter if it doesn't have any players.
    "linux"
        - Server passes the filter if it's a linux server
*/

void Steam_Matchmaking_Servers::server_details(Gameserver *g, gameserveritem_t *server)
{
    uint16 query_port = g->query_port();
    if (g->query_port() == 0xFFFF) {
        query_port = g->port();
    }

    server->m_NetAdr.Init(g->ip(), query_port, g->port());
    server->m_nPing = 0; // Directory results are not live ping measurements.
    server->m_bHadSuccessfulResponse = true;
    server->m_bDoNotRefresh = false;
    strncpy(server->m_szGameDir, g->mod_dir().c_str(), k_cbMaxGameServerGameDir - 1);
    strncpy(server->m_szMap, g->map_name().c_str(), k_cbMaxGameServerMapName - 1);
    strncpy(server->m_szGameDescription, g->game_description().c_str(), k_cbMaxGameServerGameDescription - 1);

    server->m_szGameDir[k_cbMaxGameServerGameDir - 1] = 0;
    server->m_szMap[k_cbMaxGameServerMapName - 1] = 0;
    server->m_szGameDescription[k_cbMaxGameServerGameDescription - 1] = 0;

    server->m_nAppID = g->appid();
    server->m_nPlayers = g->num_players();
    server->m_nMaxPlayers = g->max_player_count();
    server->m_nBotPlayers = g->bot_player_count();
    server->m_bPassword = g->password_protected();
    server->m_bSecure = g->secure();
    server->m_ulTimeLastPlayed = 0;
    server->m_nServerVersion = g->version();
    server->SetName(g->server_name().c_str());
    server->m_steamID = CSteamID((uint64)g->id());
    PRINT_DEBUG("server_details %llu\n", g->id());

    strncpy(server->m_szGameTags, g->tags().c_str(), k_cbMaxGameServerTags - 1);
    server->m_szGameTags[k_cbMaxGameServerTags - 1] = 0;
}

// Get details on a given server in the list, you can get the valid range of index
// values by calling GetServerCount().  You will also receive index values in 
// ISteamMatchmakingServerListResponse::ServerResponded() callbacks
gameserveritem_t *Steam_Matchmaking_Servers::GetServerDetails( HServerListRequest hRequest, int iServer )
{
    PRINT_DEBUG("GetServerDetails %p %i\n", hRequest, iServer);
    std::lock_guard<std::recursive_mutex> lock(global_mutex);

    std::vector <struct Steam_Matchmaking_Servers_Gameserver> gameservers_filtered;
    auto g = std::begin(requests);
    while (g != std::end(requests)) {
        PRINT_DEBUG("equal? %p %p\n", hRequest, g->id);
        if (g->id == hRequest) {
            gameservers_filtered = g->gameservers_filtered;
            PRINT_DEBUG("found %u\n", gameservers_filtered.size());
            break;
        }

        ++g;
    }

    if (iServer >= gameservers_filtered.size() || iServer < 0) {
        return NULL;
    }

    Gameserver *gs = &gameservers_filtered[iServer].server;
    gameserveritem_t *server = new gameserveritem_t(); //TODO: is the new here ok?
    server_details(gs, server);
    PRINT_DEBUG("Returned server details\n");
    return server;
}


// Cancel an request which is operation on the given list type.  You should call this to cancel
// any in-progress requests before destructing a callback object that may have been passed 
// to one of the above list request calls.  Not doing so may result in a crash when a callback
// occurs on the destructed object.
// Canceling a query does not release the allocated request handle.
// The request handle must be released using ReleaseRequest( hRequest )
void Steam_Matchmaking_Servers::CancelQuery( HServerListRequest hRequest )
{
    PRINT_DEBUG("CancelQuery %p\n", hRequest);
    auto g = std::begin(requests);
    while (g != std::end(requests)) {
        if (g->id == hRequest) {
            g->cancelled = true;
        }

        ++g;
    }
}
 

// Ping every server in your list again but don't update the list of servers
// Query callback installed when the server list was requested will be used
// again to post notifications and RefreshComplete, so the callback must remain
// valid until another RefreshComplete is called on it or the request
// is released with ReleaseRequest( hRequest )
void Steam_Matchmaking_Servers::RefreshQuery(HServerListRequest hServerListRequest)
{
    PRINT_DEBUG("RefreshQuery %p\\n", hServerListRequest);
    std::lock_guard<std::recursive_mutex> lock(global_mutex);
    for (auto &request : requests) {
        if (request.id != hServerListRequest || request.cancelled || request.released) continue;
        request.gameservers_filtered.clear();
        request.completed = false;
        request.callback_sent = false;
        request.failed = false;
        request.created = std::chrono::high_resolution_clock::now();
        if (request.source == STEAM_REQUEST_LAN) return;
        if (request.source == STEAM_REQUEST_SAPIE_INTERNET ||
            request.source == STEAM_REQUEST_SAPIE_FRIENDS) {
            uint32_t correlation = next_server_list_request() & 0x7fffffffu;
            if (request.old_callbacks) correlation |= 0x80000000u;
            if (correlation == 0) correlation = request.old_callbacks ? 0x80000001u : 1u;
            request.correlation_id = correlation;
        }
        if (request.source == STEAM_REQUEST_UNSUPPORTED || !SendDirectoryQuery(request)) {
            request.failed = true;
            request.completed = true;
            request.result = eServerFailedToRespond;
        }
        return;
    }
}

// Returns true if the list is currently refreshing its server list
bool Steam_Matchmaking_Servers::IsRefreshing(HServerListRequest hServerListRequest)
{
    std::lock_guard<std::recursive_mutex> lock(global_mutex);
    auto request = std::find_if(requests.begin(), requests.end(),
        [hServerListRequest](const Steam_Matchmaking_Request &item) { return item.id == hServerListRequest; });
    return request != requests.end() && !request->completed && !request->cancelled && !request->released;
}

// How many servers in the given list, GetServerDetails above takes 0... GetServerCount() - 1
int Steam_Matchmaking_Servers::GetServerCount( HServerListRequest hRequest )
{
    PRINT_DEBUG("GetServerCount %p\n", hRequest);
    std::lock_guard<std::recursive_mutex> lock(global_mutex);
    int size = 0;
    auto g = std::begin(requests);
    while (g != std::end(requests)) {
        if (g->id == hRequest) {
            size = g->gameservers_filtered.size();
            break;
        }

        ++g;
    }

    return size;
}


// Refresh a single server inside of a query (rather than all the servers )
void Steam_Matchmaking_Servers::RefreshServer( HServerListRequest hRequest, int iServer )
{
    PRINT_DEBUG("RefreshServer %p\n", hRequest);
    //TODO
}
 
static HServerQuery new_server_query()
{
    static int a;
    ++a;
    if (!a) ++a;
    return a;
}

//-----------------------------------------------------------------------------
// Queries to individual servers directly via IP/Port
//-----------------------------------------------------------------------------

// Request updated ping time and other details from a single server
HServerQuery Steam_Matchmaking_Servers::PingServer( uint32 unIP, uint16 usPort, ISteamMatchmakingPingResponse *pRequestServersResponse )
{
    PRINT_DEBUG("PingServer %hhu.%hhu.%hhu.%hhu:%hu\n", ((unsigned char *)&unIP)[3], ((unsigned char *)&unIP)[2], ((unsigned char *)&unIP)[1], ((unsigned char *)&unIP)[0], usPort);
    std::lock_guard<std::recursive_mutex> lock(global_mutex);
    Steam_Matchmaking_Servers_Direct_IP_Request r;
    r.id = new_server_query();
    r.ip = unIP;
    r.port = usPort;
    r.ping_response = pRequestServersResponse;
    r.created = std::chrono::high_resolution_clock::now();
    direct_ip_requests.push_back(r);
    return r.id;
}

// Request the list of players currently playing on a server
HServerQuery Steam_Matchmaking_Servers::PlayerDetails( uint32 unIP, uint16 usPort, ISteamMatchmakingPlayersResponse *pRequestServersResponse )
{
    PRINT_DEBUG("PlayerDetails %hhu.%hhu.%hhu.%hhu:%hu\n", ((unsigned char *)&unIP)[3], ((unsigned char *)&unIP)[2], ((unsigned char *)&unIP)[1], ((unsigned char *)&unIP)[0], usPort);
    std::lock_guard<std::recursive_mutex> lock(global_mutex);
    Steam_Matchmaking_Servers_Direct_IP_Request r;
    r.id = new_server_query();
    r.ip = unIP;
    r.port = usPort;
    r.players_response = pRequestServersResponse;
    r.created = std::chrono::high_resolution_clock::now();
    direct_ip_requests.push_back(r);
    return r.id;
}


// Request the list of rules that the server is running (See ISteamGameServer::SetKeyValue() to set the rules server side)
HServerQuery Steam_Matchmaking_Servers::ServerRules( uint32 unIP, uint16 usPort, ISteamMatchmakingRulesResponse *pRequestServersResponse )
{
    PRINT_DEBUG("ServerRules %hhu.%hhu.%hhu.%hhu:%hu\n", ((unsigned char *)&unIP)[3], ((unsigned char *)&unIP)[2], ((unsigned char *)&unIP)[1], ((unsigned char *)&unIP)[0], usPort);
    std::lock_guard<std::recursive_mutex> lock(global_mutex);
    Steam_Matchmaking_Servers_Direct_IP_Request r;
    r.id = new_server_query();
    r.ip = unIP;
    r.port = usPort;
    r.rules_response = pRequestServersResponse;
    r.created = std::chrono::high_resolution_clock::now();
    direct_ip_requests.push_back(r);
    return r.id;
}


// Cancel an outstanding Ping/Players/Rules query from above.  You should call this to cancel
// any in-progress requests before destructing a callback object that may have been passed 
// to one of the above calls to avoid crashing when callbacks occur.
void Steam_Matchmaking_Servers::CancelServerQuery( HServerQuery hServerQuery )
{
    PRINT_DEBUG("CancelServerQuery\n");
    std::lock_guard<std::recursive_mutex> lock(global_mutex);
    auto r = std::find_if(direct_ip_requests.begin(), direct_ip_requests.end(), [&hServerQuery](Steam_Matchmaking_Servers_Direct_IP_Request const& item) { return item.id == hServerQuery; });
    if (direct_ip_requests.end() == r) return;
    direct_ip_requests.erase(r);
}

void Steam_Matchmaking_Servers::RunCallbacks()
{
    PRINT_DEBUG("Steam_Matchmaking_Servers::RunCallbacks\\n");

    {
        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        auto server = std::begin(gameservers);
        while (server != std::end(gameservers)) {
            if (check_timedout(server->last_recv, SERVER_TIMEOUT)) {
                server = gameservers.erase(server);
            } else {
                ++server;
            }
        }
    }

    std::vector<Steam_Matchmaking_Request> completed_requests;
    {
        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        for (auto &request : requests) {
            if (request.cancelled || request.released) continue;
            if (!request.completed &&
                (request.source == STEAM_REQUEST_SAPIE_INTERNET || request.source == STEAM_REQUEST_SAPIE_FRIENDS) &&
                check_timedout(request.created, SERVER_DIRECTORY_TIMEOUT)) {
                request.failed = true;
                request.completed = true;
                request.result = eServerFailedToRespond;
            }
            if (!request.completed && request.source == STEAM_REQUEST_LAN) {
                request.gameservers_filtered.clear();
                for (const auto &server : gameservers) {
                    if (server.server.appid() == request.appid) {
                        request.gameservers_filtered.push_back(server);
                    }
                }
                request.result = request.gameservers_filtered.empty()
                    ? eNoServersListedOnMasterServer : eServerResponded;
                request.completed = true;
            }
            if (request.completed && !request.callback_sent) {
                request.callback_sent = true;
                completed_requests.push_back(request);
            }
        }
    }

    // Callback invocation is outside the request lock: games may release or
    // cancel requests from inside ServerResponded/RefreshComplete.
    for (auto &request : completed_requests) {
        int index = 0;
        if (request.callbacks) {
            for (index = 0; index < static_cast<int>(request.gameservers_filtered.size()); ++index) {
                request.callbacks->ServerResponded(request.id, index);
            }
            request.callbacks->RefreshComplete(request.id, request.result);
        }
        if (request.old_callbacks) {
            for (index = 0; index < static_cast<int>(request.gameservers_filtered.size()); ++index) {
                request.old_callbacks->ServerResponded(index);
            }
            request.old_callbacks->RefreshComplete(request.result);
        }
    }

    std::vector <struct Steam_Matchmaking_Servers_Direct_IP_Request> direct_ip_requests_temp;
    auto dip = std::begin(direct_ip_requests);
    while (dip != std::end(direct_ip_requests)) {
        if (check_timedout(dip->created, DIRECT_IP_DELAY)) {
            direct_ip_requests_temp.push_back(*dip);
            dip = direct_ip_requests.erase(dip);
        } else {
            ++dip;
        }
    }

    for (auto &r : direct_ip_requests_temp) {
        PRINT_DEBUG("dip request: %lu:%hu\n", r.ip, r.port);
        for (auto &g : gameservers) {
            PRINT_DEBUG("server: %lu:%hu\n", g.server.ip(), g.server.query_port());
            uint16 query_port = g.server.query_port();
            if (query_port == 0xFFFF) {
                query_port = g.server.port();
            }

            if (query_port == r.port && g.server.ip() == r.ip) {
                if (r.rules_response) {
                    int number_rules = g.server.values().size();
                    PRINT_DEBUG("rules: %lu\n", number_rules);
                    auto rule = g.server.values().begin();
                    for (int i = 0; i < number_rules; ++i) {
                        PRINT_DEBUG("RULE %s %s\n", rule->first.c_str(), rule->second.c_str());
                        r.rules_response->RulesResponded(rule->first.c_str(), rule->second.c_str());
                        ++rule;
                    }

                    r.rules_response->RulesRefreshComplete();
                    r.rules_response = NULL;
                }

                if (r.ping_response) {
                    gameserveritem_t server;
                    server_details(&(g.server), &server);
                    r.ping_response->ServerResponded(server);
                    r.ping_response = NULL;
                }
                //TODO: players response
            }
        }

        if (r.rules_response) r.rules_response->RulesRefreshComplete();
        //TODO: player response
        if (r.players_response) r.players_response->PlayersRefreshComplete();
        if (r.ping_response) r.ping_response->ServerFailedToRespond();
    }
}

void Steam_Matchmaking_Servers::Callback(Common_Message *msg)
{
    if (!msg || !msg->has_gameserver()) return;

    // Directory query results are authored by the SAPIE server, carry source_id
    // zero, and are correlated through dest_id. Ordinary game-server broadcasts
    // have a nonzero source identity and continue into the LAN cache below.
    if (msg->source_id() == 0 && msg->dest_id() != 0) {
        std::lock_guard<std::recursive_mutex> lock(global_mutex);
        for (auto &request : requests) {
            if (request.correlation_id != msg->dest_id() ||
                request.cancelled || request.released || request.completed) {
                continue;
            }
            const Gameserver &server = msg->gameserver();
            if (server.offline() && server.id() == 0) {
                request.failed = server.product() != kSapieDirectoryResultComplete;
                request.completed = true;
                request.result = request.failed
                    ? eServerFailedToRespond
                    : (request.gameservers_filtered.empty()
                        ? eNoServersListedOnMasterServer : eServerResponded);
            } else {
                Steam_Matchmaking_Servers_Gameserver entry;
                entry.server = server;
                entry.last_recv = std::chrono::high_resolution_clock::now();
                request.gameservers_filtered.push_back(entry);
            }
            return;
        }
        return;
    }

    const Gameserver &advertised = msg->gameserver();
    if (advertised.offline()) {
        for (auto &server : gameservers) {
            if (server.server.id() == advertised.id()) {
                server.last_recv = std::chrono::high_resolution_clock::time_point();
            }
        }
        return;
    }

    bool already = false;
    for (auto &server : gameservers) {
        if (server.server.id() == advertised.id()) {
            server.last_recv = std::chrono::high_resolution_clock::now();
            server.server = advertised;
            server.server.set_ip(msg->source_ip());
            already = true;
            break;
        }
    }
    if (!already) {
        Steam_Matchmaking_Servers_Gameserver entry;
        entry.last_recv = std::chrono::high_resolution_clock::now();
        entry.server = advertised;
        entry.server.set_ip(msg->source_ip());
        gameservers.push_back(entry);
    }
}
