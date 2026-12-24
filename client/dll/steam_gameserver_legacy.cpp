#include "steam_gameserver.h"
#include "../sdk_includes/steam_api.h"
#include "steam_gameserver_legacy.h"

bool Steam_GameServer_Legacy001::GSSendUserConnect( CSteamID steamID, uint32 unIPPublic, uint32 unk ) { return false; }
bool Steam_GameServer_Legacy001::GSSendUserDisconnect( CSteamID steamID ) { return false; }
bool Steam_GameServer_Legacy001::GSSendUserStatusResponse( CSteamID steamID, int nSecondsConnected, int nSecondsSinceLast ) { return false; }
bool Steam_GameServer_Legacy001::Obsolete_GSSetStatus( int32 nAppIdServed, uint32 unServerFlags, int cPlayers, int cPlayersMax, int cBotPlayers, int unGamePort, const char *pchServerName, const char *pchGameDir, const char *pchMapName, const char *pchVersion ) { return false; }

void Steam_GameServer_Legacy002::LogOn() { real->LogOn(); }
void Steam_GameServer_Legacy002::LogOff() { real->LogOff(); }
bool Steam_GameServer_Legacy002::BLoggedOn() { return real->BLoggedOn(); }
void Steam_GameServer_Legacy002::GSSetSpawnCount( uint32 ucSpawn ) { /* no direct equivalent */ }
bool Steam_GameServer_Legacy002::GSGetSteam2GetEncryptionKeyToSendToNewClient( void *pvEncryptionKey, uint32 *pcbEncryptionKey, uint32 cbMaxEncryptionKey ) { return false; }
bool Steam_GameServer_Legacy002::GSSendSteam2UserConnect( uint32 unUserID, const void *pvRawKey, uint32 unKeyLen, uint32 unIPPublic, uint16 usPort, const void *pvCookie, uint32 cubCookie ) { return false; }
bool Steam_GameServer_Legacy002::GSSendSteam3UserConnect( CSteamID steamID, uint32 unIPPublic, const void *pvCookie, uint32 cubCookie ) { return false; }
bool Steam_GameServer_Legacy002::GSRemoveUserConnect( uint32 unUserID ) { return false; }
bool Steam_GameServer_Legacy002::GSSendUserDisconnect( CSteamID steamID, uint32 unUserID ) { return false; }
bool Steam_GameServer_Legacy002::GSSendUserStatusResponse( CSteamID steamID, int nSecondsConnected, int nSecondsSinceLast ) { return false; }
bool Steam_GameServer_Legacy002::Obsolete_GSSetStatus( int32 nAppIdServed, uint32 unServerFlags, int cPlayers, int cPlayersMax, int cBotPlayers, int unGamePort, const char *pchServerName, const char *pchGameDir, const char *pchMapName, const char *pchVersion ) { return false; }
bool Steam_GameServer_Legacy002::GSUpdateStatus( int cPlayers, int cPlayersMax, int cBotPlayers, const char *pchServerName, const char *pchMapName ) { return false; }
bool Steam_GameServer_Legacy002::BSecure() { return real->BSecure(); }
CSteamID Steam_GameServer_Legacy002::GetSteamID() { return real->GetSteamID(); }
bool Steam_GameServer_Legacy002::GSSetServerType( int32 nGameAppId, uint32 unServerFlags, uint32 unGameIP, uint32 unGamePort, const char *pchGameDir, const char *pchVersion ) { /* old sig differs */ return false; }
bool Steam_GameServer_Legacy002::GSSetServerType2( int32 nGameAppId, uint32 unServerFlags, uint32 unGameIP, uint16 unGamePort, uint16 unSpectatorPort, uint16 usQueryPort, const char *pchGameDir, const char *pchVersion, bool bLANMode ) { return false; }
bool Steam_GameServer_Legacy002::GSUpdateStatus2( int cPlayers, int cPlayersMax, int cBotPlayers, const char *pchServerName, const char *pSpectatorServerName, const char *pchMapName ) { return false; }
bool Steam_GameServer_Legacy002::GSCreateUnauthenticatedUser( CSteamID *pSteamID ) { return false; }
bool Steam_GameServer_Legacy002::GSSetUserData( CSteamID steamID, const char *pPlayerName, uint32 nFrags ) { return false; }
void Steam_GameServer_Legacy002::GSUpdateSpectatorPort( uint16 unSpectatorPort ) { }
void Steam_GameServer_Legacy002::GSSetGameType( const char *pchType ) { }

void Steam_GameServer_Legacy003::LogOn() { real->LogOn(); }
void Steam_GameServer_Legacy003::LogOff() { real->LogOff(); }
bool Steam_GameServer_Legacy003::BLoggedOn() { return real->BLoggedOn(); }
bool Steam_GameServer_Legacy003::BSecure() { return real->BSecure(); }
CSteamID Steam_GameServer_Legacy003::GetSteamID() { return real->GetSteamID(); }
bool Steam_GameServer_Legacy003::GSGetSteam2GetEncryptionKeyToSendToNewClient( void *pvEncryptionKey, uint32 *pcbEncryptionKey, uint32 cbMaxEncryptionKey ) { return false; }
bool Steam_GameServer_Legacy003::GSSendUserConnect( uint32 unUserID, uint32 unIPPublic, uint16 usPort, const void *pvCookie, uint32 cubCookie ) { return false; }
bool Steam_GameServer_Legacy003::GSRemoveUserConnect( uint32 unUserID ) { return false; }
bool Steam_GameServer_Legacy003::GSSendUserDisconnect( CSteamID steamID, uint32 unUserID ) { return false; }
void Steam_GameServer_Legacy003::GSSetSpawnCount( uint32 ucSpawn ) { /* no direct equivalent */ }
bool Steam_GameServer_Legacy003::GSSetServerType( int32 nGameAppId, uint32 unServerFlags, uint32 unGameIP, uint16 unGamePort, uint16 unSpectatorPort, uint16 usQueryPort, const char *pchGameDir, const char *pchVersion, bool bLANMode ) { /* old sig differs */ return false; }
bool Steam_GameServer_Legacy003::GSUpdateStatus( int cPlayers, int cPlayersMax, int cBotPlayers, const char *pchServerName, const char *pSpectatorServerName, const char *pchMapName ) { return false; }
bool Steam_GameServer_Legacy003::GSCreateUnauthenticatedUser( CSteamID *pSteamID ) { return false; }
bool Steam_GameServer_Legacy003::GSSetUserData( CSteamID steamID, const char *pPlayerName, uint32 nFrags ) { return false; }
void Steam_GameServer_Legacy003::GSUpdateSpectatorPort( uint16 unSpectatorPort ) { }
void Steam_GameServer_Legacy003::GSSetGameType( const char *pchType ) { }
bool Steam_GameServer_Legacy003::GSGetUserAchievementStatus( CSteamID steamID, const char *pchAchievementName ) { return false; }
