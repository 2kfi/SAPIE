#include "steam_matchmaking_servers.h"
#include "../sdk_includes/steam_api.h"
#include "steam_matchmaking_servers_legacy.h"

HServerListRequest Steam_MatchmakingServers_Legacy003::RequestInternetServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse ) { return 0; }
HServerListRequest Steam_MatchmakingServers_Legacy003::RequestLANServerList( AppId_t iApp, ISteamMatchmakingServerListResponse *pRequestServersResponse ) { return 0; }
HServerListRequest Steam_MatchmakingServers_Legacy003::RequestFriendsServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse ) { return 0; }
HServerListRequest Steam_MatchmakingServers_Legacy003::RequestFavoritesServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse ) { return 0; }
HServerListRequest Steam_MatchmakingServers_Legacy003::RequestHistoryServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse ) { return 0; }
HServerListRequest Steam_MatchmakingServers_Legacy003::RequestSpectatorServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse ) { return 0; }
void Steam_MatchmakingServers_Legacy003::ReleaseRequest( HServerListRequest hServerListRequest ) {  }
gameserveritem_t * Steam_MatchmakingServers_Legacy003::GetServerDetails( HServerListRequest hRequest, int iServer ) { return NULL; }
void Steam_MatchmakingServers_Legacy003::CancelQuery( HServerListRequest hRequest ) {  }
void Steam_MatchmakingServers_Legacy003::RefreshQuery( HServerListRequest hRequest ) {  }
bool Steam_MatchmakingServers_Legacy003::IsRefreshing( HServerListRequest hRequest ) { return false; }
int Steam_MatchmakingServers_Legacy003::GetServerCount( HServerListRequest hRequest ) { return 0; }
void Steam_MatchmakingServers_Legacy003::RefreshServer( HServerListRequest hRequest, int iServer ) {  }
HServerQuery Steam_MatchmakingServers_Legacy003::PingServer( uint32 unIP, uint16 usPort, ISteamMatchmakingPingResponse *pRequestServersResponse ) { return 0; }
HServerQuery Steam_MatchmakingServers_Legacy003::PlayerDetails( uint32 unIP, uint16 usPort, ISteamMatchmakingPlayersResponse *pRequestServersResponse ) { return 0; }
HServerQuery Steam_MatchmakingServers_Legacy003::ServerRules( uint32 unIP, uint16 usPort, ISteamMatchmakingRulesResponse *pRequestServersResponse ) { return 0; }
HServerQuery Steam_MatchmakingServers_Legacy003::ServerFriends( uint32 unIP, uint16 usPort, ISteamMatchmakingServerFriendsResponse *pRequestServersResponse ) { return 0; }
void Steam_MatchmakingServers_Legacy003::CancelServerQuery( HServerQuery hServerQuery ) {  }
