#ifndef SAPIE_STEAM_GAMESERVER_LEGACY_H
#define SAPIE_STEAM_GAMESERVER_LEGACY_H
class Steam_GameServer;
#include "../sdk_includes/isteamgameserver001.h"
#include "../sdk_includes/isteamgameserver002.h"
#include "../sdk_includes/isteamgameserver003.h"

class Steam_GameServer_Legacy001 : public ISteamGameServer001 {
    Steam_GameServer *real;
public:
    explicit Steam_GameServer_Legacy001(Steam_GameServer *r) : real(r) {}
    bool GSSendUserConnect( CSteamID steamID, uint32 unIPPublic, uint32 unk );
    bool GSSendUserDisconnect( CSteamID steamID );
    bool GSSendUserStatusResponse( CSteamID steamID, int nSecondsConnected, int nSecondsSinceLast );
    bool Obsolete_GSSetStatus( int32 nAppIdServed, uint32 unServerFlags, int cPlayers, int cPlayersMax, int cBotPlayers, int unGamePort, const char *pchServerName, const char *pchGameDir, const char *pchMapName, const char *pchVersion );
};

class Steam_GameServer_Legacy002 : public ISteamGameServer002 {
    Steam_GameServer *real;
public:
    explicit Steam_GameServer_Legacy002(Steam_GameServer *r) : real(r) {}
    void LogOn();
    void LogOff();
    bool BLoggedOn();
    void GSSetSpawnCount( uint32 ucSpawn );
    bool GSGetSteam2GetEncryptionKeyToSendToNewClient( void *pvEncryptionKey, uint32 *pcbEncryptionKey, uint32 cbMaxEncryptionKey );
    bool GSSendSteam2UserConnect( uint32 unUserID, const void *pvRawKey, uint32 unKeyLen, uint32 unIPPublic, uint16 usPort, const void *pvCookie, uint32 cubCookie );
    bool GSSendSteam3UserConnect( CSteamID steamID, uint32 unIPPublic, const void *pvCookie, uint32 cubCookie );
    bool GSRemoveUserConnect( uint32 unUserID );
    bool GSSendUserDisconnect( CSteamID steamID, uint32 unUserID );
    bool GSSendUserStatusResponse( CSteamID steamID, int nSecondsConnected, int nSecondsSinceLast );
    bool Obsolete_GSSetStatus( int32 nAppIdServed, uint32 unServerFlags, int cPlayers, int cPlayersMax, int cBotPlayers, int unGamePort, const char *pchServerName, const char *pchGameDir, const char *pchMapName, const char *pchVersion );
    bool GSUpdateStatus( int cPlayers, int cPlayersMax, int cBotPlayers, const char *pchServerName, const char *pchMapName );
    bool BSecure();
    CSteamID GetSteamID();
    bool GSSetServerType( int32 nGameAppId, uint32 unServerFlags, uint32 unGameIP, uint32 unGamePort, const char *pchGameDir, const char *pchVersion );
    bool GSSetServerType2( int32 nGameAppId, uint32 unServerFlags, uint32 unGameIP, uint16 unGamePort, uint16 unSpectatorPort, uint16 usQueryPort, const char *pchGameDir, const char *pchVersion, bool bLANMode );
    bool GSUpdateStatus2( int cPlayers, int cPlayersMax, int cBotPlayers, const char *pchServerName, const char *pSpectatorServerName, const char *pchMapName );
    bool GSCreateUnauthenticatedUser( CSteamID *pSteamID );
    bool GSSetUserData( CSteamID steamID, const char *pPlayerName, uint32 nFrags );
    void GSUpdateSpectatorPort( uint16 unSpectatorPort );
    void GSSetGameType( const char *pchType );
};

class Steam_GameServer_Legacy003 : public ISteamGameServer003 {
    Steam_GameServer *real;
public:
    explicit Steam_GameServer_Legacy003(Steam_GameServer *r) : real(r) {}
    void LogOn();
    void LogOff();
    bool BLoggedOn();
    bool BSecure();
    CSteamID GetSteamID();
    bool GSGetSteam2GetEncryptionKeyToSendToNewClient( void *pvEncryptionKey, uint32 *pcbEncryptionKey, uint32 cbMaxEncryptionKey );
    bool GSSendUserConnect( uint32 unUserID, uint32 unIPPublic, uint16 usPort, const void *pvCookie, uint32 cubCookie );
    bool GSRemoveUserConnect( uint32 unUserID );
    bool GSSendUserDisconnect( CSteamID steamID, uint32 unUserID );
    void GSSetSpawnCount( uint32 ucSpawn );
    bool GSSetServerType( int32 nGameAppId, uint32 unServerFlags, uint32 unGameIP, uint16 unGamePort, uint16 unSpectatorPort, uint16 usQueryPort, const char *pchGameDir, const char *pchVersion, bool bLANMode );
    bool GSUpdateStatus( int cPlayers, int cPlayersMax, int cBotPlayers, const char *pchServerName, const char *pSpectatorServerName, const char *pchMapName );
    bool GSCreateUnauthenticatedUser( CSteamID *pSteamID );
    bool GSSetUserData( CSteamID steamID, const char *pPlayerName, uint32 nFrags );
    void GSUpdateSpectatorPort( uint16 unSpectatorPort );
    void GSSetGameType( const char *pchType );
    bool GSGetUserAchievementStatus( CSteamID steamID, const char *pchAchievementName );
};

#endif // SAPIE_STEAM_GAMESERVER_LEGACY_H
