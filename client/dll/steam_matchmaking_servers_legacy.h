#ifndef SAPIE_MATCHMAKING_SERVERS_LEGACY_H
#define SAPIE_MATCHMAKING_SERVERS_LEGACY_H
#include "steam_matchmaking_servers.h"
#include "../sdk_includes/isteammatchmakingservers003.h"

class Steam_MatchmakingServers_Legacy003 : public ISteamMatchmakingServers003 {
    Steam_Matchmaking_Servers *real;
public:
    explicit Steam_MatchmakingServers_Legacy003(Steam_Matchmaking_Servers *r) : real(r) {}
    HServerListRequest RequestInternetServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse );
    HServerListRequest RequestLANServerList( AppId_t iApp, ISteamMatchmakingServerListResponse *pRequestServersResponse );
    HServerListRequest RequestFriendsServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse );
    HServerListRequest RequestFavoritesServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse );
    HServerListRequest RequestHistoryServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse );
    HServerListRequest RequestSpectatorServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse );
    void ReleaseRequest( HServerListRequest hServerListRequest );
    gameserveritem_t * GetServerDetails( HServerListRequest hRequest, int iServer );
    void CancelQuery( HServerListRequest hRequest );
    void RefreshQuery( HServerListRequest hRequest );
    bool IsRefreshing( HServerListRequest hRequest );
    int GetServerCount( HServerListRequest hRequest );
    void RefreshServer( HServerListRequest hRequest, int iServer );
    HServerQuery PingServer( uint32 unIP, uint16 usPort, ISteamMatchmakingPingResponse *pRequestServersResponse );
    HServerQuery PlayerDetails( uint32 unIP, uint16 usPort, ISteamMatchmakingPlayersResponse *pRequestServersResponse );
    HServerQuery ServerRules( uint32 unIP, uint16 usPort, ISteamMatchmakingRulesResponse *pRequestServersResponse );
    HServerQuery ServerFriends( uint32 unIP, uint16 usPort, ISteamMatchmakingServerFriendsResponse *pRequestServersResponse );
    void CancelServerQuery( HServerQuery hServerQuery );
};

#endif // SAPIE_MATCHMAKING_SERVERS_LEGACY_H