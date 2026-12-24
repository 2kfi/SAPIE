#ifndef ISTEAMMATCHMAKINGSERVERS003_H
#define ISTEAMMATCHMAKINGSERVERS003_H
#ifdef STEAM_WIN32
#pragma once
#endif

class ISteamMatchmakingServers003
{
public:
	virtual HServerListRequest RequestInternetServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse ) = 0;
	virtual HServerListRequest RequestLANServerList( AppId_t iApp, ISteamMatchmakingServerListResponse *pRequestServersResponse ) = 0;
	virtual HServerListRequest RequestFriendsServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse ) = 0;
	virtual HServerListRequest RequestFavoritesServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse ) = 0;
	virtual HServerListRequest RequestHistoryServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse ) = 0;
	virtual HServerListRequest RequestSpectatorServerList( AppId_t iApp, MatchMakingKeyValuePair_t **ppchFilters, uint32 nFilters, ISteamMatchmakingServerListResponse *pRequestServersResponse ) = 0;
	virtual void ReleaseRequest( HServerListRequest hServerListRequest ) = 0;
	virtual gameserveritem_t * GetServerDetails( HServerListRequest hRequest, int iServer ) = 0;
	virtual void CancelQuery( HServerListRequest hRequest ) = 0;
	virtual void RefreshQuery( HServerListRequest hRequest ) = 0;
	virtual bool IsRefreshing( HServerListRequest hRequest ) = 0;
	virtual int GetServerCount( HServerListRequest hRequest ) = 0;
	virtual void RefreshServer( HServerListRequest hRequest, int iServer ) = 0;
	virtual HServerQuery PingServer( uint32 unIP, uint16 usPort, ISteamMatchmakingPingResponse *pRequestServersResponse ) = 0;
	virtual HServerQuery PlayerDetails( uint32 unIP, uint16 usPort, ISteamMatchmakingPlayersResponse *pRequestServersResponse ) = 0;
	virtual HServerQuery ServerRules( uint32 unIP, uint16 usPort, ISteamMatchmakingRulesResponse *pRequestServersResponse ) = 0;
	virtual HServerQuery ServerFriends( uint32 unIP, uint16 usPort, ISteamMatchmakingServerFriendsResponse *pRequestServersResponse ) = 0;
	virtual void CancelServerQuery( HServerQuery hServerQuery ) = 0;
};
#endif // ISTEAMMATCHMAKINGSERVERS003_H
