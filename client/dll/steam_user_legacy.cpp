#include "steam_user.h"
#include "../sdk_includes/steam_api.h"
#include "steam_user_legacy.h"

void Steam_User_Legacy001::Init( ICMCallback001 *cmcallback, ISteam2Auth *steam2auth ) { }
int Steam_User_Legacy001::ProcessCall( int unk ) { return 0; }
void Steam_User_Legacy001::LogOn_old( CSteamID &steamID ) { }
void Steam_User_Legacy001::LogOff() { real->LogOff(); }
bool Steam_User_Legacy001::BLoggedOn() { return real->BLoggedOn(); }
bool Steam_User_Legacy001::BConnected() { return real->BConnected(); }
int Steam_User_Legacy001::CreateAccount( const char *unk1, uint8 *unk2, uint8 *unk3, const char *unk4, int unk5, uint8 *unk6 ) { return 0; }
bool Steam_User_Legacy001::IsVACBanned( int nGameID ) { return false; }
bool Steam_User_Legacy001::RequireShowVACBannedMessage( int nGameID ) { return false; }
void Steam_User_Legacy001::AcknowledgeVACBanning( int nGameID ) { }
bool Steam_User_Legacy001::GSSendLogonRequest( CSteamID &steamID ) { return false; }
bool Steam_User_Legacy001::GSSendDisconnect( CSteamID &steamID ) { return false; }
bool Steam_User_Legacy001::GSSendStatusResponse( CSteamID &steamID, int nSecondsConnected, int nSecondsSinceLast ) { return false; }
bool Steam_User_Legacy001::GSSetStatus( int32 nAppIdServed, uint32 unServerFlags, int cPlayers, int cPlayersMax ) { return false; }
int Steam_User_Legacy001::NClientGameIDAdd( int nGameID ) { return 0; }
void Steam_User_Legacy001::RemoveClientGame( int nClientGameID ) { }
void Steam_User_Legacy001::SetClientGameServer( int nClientGameID, uint32 unIPServer, uint16 usPortServer ) { }
void Steam_User_Legacy001::Test_SuspendActivity() { }
void Steam_User_Legacy001::Test_ResumeActivity() { }
void Steam_User_Legacy001::Test_SendVACResponse( int nClientGameID, uint8 *pubResponse, int cubResponse ) { }
void Steam_User_Legacy001::Test_SetFakePrivateIP( uint32 unIPPrivate ) { }
void Steam_User_Legacy001::Test_SendBigMessage() { }
bool Steam_User_Legacy001::Test_BBigMessageResponseReceived() { return false; }
void Steam_User_Legacy001::Test_SetPktLossPct( int nPct ) { }
void Steam_User_Legacy001::Test_SetForceTCP( bool bForceTCP ) { }
void Steam_User_Legacy001::Test_Heartbeat() { }
void Steam_User_Legacy001::Test_FakeDisconnect() { }
EUniverse Steam_User_Legacy001::Test_GetEUniverse() { return 0; }

void Steam_User_Legacy002::Init( ICMCallback *cmcallback, ISteam2Auth *steam2auth ) { }
int Steam_User_Legacy002::ProcessCall( int unk ) { return 0; }
void Steam_User_Legacy002::LogOn_old( CSteamID &steamID ) { }
void Steam_User_Legacy002::LogOff() { real->LogOff(); }
bool Steam_User_Legacy002::BLoggedOn() { return real->BLoggedOn(); }
ELogonState Steam_User_Legacy002::GetLogonState() { return real->BLoggedOn() ? (ELogonState)4 : (ELogonState)0; }
bool Steam_User_Legacy002::BConnected() { return real->BConnected(); }
int Steam_User_Legacy002::CreateAccount( const char *unk1, uint8 *unk2, uint8 *unk3, const char *unk4, int unk5, uint8 *unk6 ) { return 0; }
bool Steam_User_Legacy002::IsVACBanned( int nGameID ) { return false; }
bool Steam_User_Legacy002::RequireShowVACBannedMessage( int nGameID ) { return false; }
void Steam_User_Legacy002::AcknowledgeVACBanning( int nGameID ) { }
bool Steam_User_Legacy002::GSSendLogonRequest( CSteamID &steamID ) { return false; }
bool Steam_User_Legacy002::GSSendDisconnect( CSteamID &steamID ) { return false; }
bool Steam_User_Legacy002::GSSendStatusResponse( CSteamID &steamID, int nSecondsConnected, int nSecondsSinceLast ) { return false; }
bool Steam_User_Legacy002::GSSetStatus( int32 nAppIdServed, uint32 unServerFlags, int cPlayers, int cPlayersMax, int cBotPlayers, int unGamePort, const char *pchServerName, const char *pchGameDir, const char *pchMapName, const char *pchVersion ) { return false; }
int Steam_User_Legacy002::NClientGameIDAdd( int nGameID ) { return 0; }
void Steam_User_Legacy002::RemoveClientGame( int nClientGameID ) { }
void Steam_User_Legacy002::SetClientGameServer( int nClientGameID, uint32 unIPServer, uint16 usPortServer ) { }
void Steam_User_Legacy002::Test_SuspendActivity() { }
void Steam_User_Legacy002::Test_ResumeActivity() { }
void Steam_User_Legacy002::Test_SendVACResponse( int nClientGameID, uint8 *pubResponse, int cubResponse ) { }
void Steam_User_Legacy002::Test_SetFakePrivateIP( uint32 unIPPrivate ) { }
void Steam_User_Legacy002::Test_SendBigMessage() { }
bool Steam_User_Legacy002::Test_BBigMessageResponseReceived() { return false; }
void Steam_User_Legacy002::Test_SetPktLossPct( int nPct ) { }
void Steam_User_Legacy002::Test_SetForceTCP( bool bForceTCP ) { }
void Steam_User_Legacy002::Test_SetMaxUDPConnectionAttempts( int unk1 ) { }
void Steam_User_Legacy002::Test_Heartbeat() { }
void Steam_User_Legacy002::Test_FakeDisconnect() { }
EUniverse Steam_User_Legacy002::Test_GetEUniverse() { return 0; }

HSteamUser Steam_User_Legacy004::GetHSteamUser() { return real->GetHSteamUser(); }
void Steam_User_Legacy004::LogOn( CSteamID steamID ) { real->LogOn(steamID); }
void Steam_User_Legacy004::LogOff() { real->LogOff(); }
bool Steam_User_Legacy004::BLoggedOn() { return real->BLoggedOn(); }
ELogonState Steam_User_Legacy004::GetLogonState() { return real->BLoggedOn() ? (ELogonState)4 : (ELogonState)0; }
bool Steam_User_Legacy004::BConnected() { return real->BConnected(); }
CSteamID Steam_User_Legacy004::GetSteamID() { return real->GetSteamID(); }
bool Steam_User_Legacy004::IsVACBanned( int nGameID ) { return false; }
bool Steam_User_Legacy004::RequireShowVACBannedMessage( int nGameID ) { return false; }
void Steam_User_Legacy004::AcknowledgeVACBanning( int nGameID ) { }
int Steam_User_Legacy004::NClientGameIDAdd( int nGameID ) { return 0; }
void Steam_User_Legacy004::RemoveClientGame( int nClientGameID ) { }
void Steam_User_Legacy004::SetClientGameServer( int nClientGameID, uint32 unIPServer, uint16 usPortServer ) { }
void Steam_User_Legacy004::SetSteam2Ticket( uint8 *pubTicket, int cubTicket ) { }
void Steam_User_Legacy004::AddServerNetAddress( uint32 unIP, uint16 unPort ) { }
bool Steam_User_Legacy004::SetEmail( const char *pchEmail ) { return false; }
int Steam_User_Legacy004::GetSteamGameConnectToken( void *pBlob, int cbMaxBlob ) { return 0; }
bool Steam_User_Legacy004::SetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, const char *pchValue ) { return false; }
bool Steam_User_Legacy004::GetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, char *pchValue, int cbValue ) { return false; }
bool Steam_User_Legacy004::SetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int iValue ) { return false; }
bool Steam_User_Legacy004::GetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int *piValue ) { return false; }
int Steam_User_Legacy004::InitiateGameConnection( void *pBlob, int cbMaxBlob, CSteamID steamID, int nGameAppID, uint32 unIPServer, uint16 usPortServer, bool bSecure ) { return 0; }
void Steam_User_Legacy004::TerminateGameConnection( uint32 unIPServer, uint16 usPortServer ) { real->TerminateGameConnection(unIPServer, usPortServer); }
void Steam_User_Legacy004::SetSelfAsPrimaryChatDestination() { }
bool Steam_User_Legacy004::IsPrimaryChatDestination() { return false; }
void Steam_User_Legacy004::RequestLegacyCDKey( uint32 iAppID ) { }

HSteamUser Steam_User_Legacy005::GetHSteamUser() { return real->GetHSteamUser(); }
void Steam_User_Legacy005::LogOn( CSteamID steamID ) { real->LogOn(steamID); }
void Steam_User_Legacy005::LogOff() { real->LogOff(); }
bool Steam_User_Legacy005::BLoggedOn() { return real->BLoggedOn(); }
ELogonState Steam_User_Legacy005::GetLogonState() { return real->BLoggedOn() ? (ELogonState)4 : (ELogonState)0; }
bool Steam_User_Legacy005::BConnected() { return real->BConnected(); }
CSteamID Steam_User_Legacy005::GetSteamID() { return real->GetSteamID(); }
bool Steam_User_Legacy005::IsVACBanned( int nGameID ) { return false; }
bool Steam_User_Legacy005::RequireShowVACBannedMessage( int nAppID ) { return false; }
void Steam_User_Legacy005::AcknowledgeVACBanning( int nAppID ) { }
void Steam_User_Legacy005::SetSteam2Ticket( uint8 *pubTicket, int cubTicket ) { }
void Steam_User_Legacy005::AddServerNetAddress( uint32 unIP, uint16 unPort ) { }
bool Steam_User_Legacy005::SetEmail( const char *pchEmail ) { return false; }
bool Steam_User_Legacy005::SetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, const char *pchValue ) { return false; }
bool Steam_User_Legacy005::GetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, char *pchValue, int cbValue ) { return false; }
bool Steam_User_Legacy005::SetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int iValue ) { return false; }
bool Steam_User_Legacy005::GetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int *piValue ) { return false; }
int Steam_User_Legacy005::InitiateGameConnection( void *pBlob, int cbMaxBlob, CSteamID steamID, CGameID gameID, uint32 unIPServer, uint16 usPortServer, bool bSecure ) { return 0; }
void Steam_User_Legacy005::TerminateGameConnection( uint32 unIPServer, uint16 usPortServer ) { real->TerminateGameConnection(unIPServer, usPortServer); }
void Steam_User_Legacy005::SetSelfAsPrimaryChatDestination() { }
bool Steam_User_Legacy005::IsPrimaryChatDestination() { return false; }
void Steam_User_Legacy005::RequestLegacyCDKey( uint32 nAppID ) { }
bool Steam_User_Legacy005::SendGuestPassByEmail( const char *pchEmailAccount, GID_t gidGuestPassID, bool bResending ) { return false; }
bool Steam_User_Legacy005::SendGuestPassByAccountID( uint32 uAccountID, GID_t gidGuestPassID, bool bResending ) { return false; }
bool Steam_User_Legacy005::AckGuestPass( const char *pchGuestPassCode ) { return false; }
bool Steam_User_Legacy005::RedeemGuestPass( const char *pchGuestPassCode ) { return false; }
uint32 Steam_User_Legacy005::GetGuestPassToGiveCount() { return 0; }
uint32 Steam_User_Legacy005::GetGuestPassToRedeemCount() { return 0; }
RTime32 Steam_User_Legacy005::GetGuestPassLastUpdateTime() { return 0; }
bool Steam_User_Legacy005::GetGuestPassToGiveInfo( uint32 nPassIndex, GID_t *pgidGuestPassID, PackageId_t *pnPackageID, RTime32 *pRTime32Created, RTime32 *pRTime32Expiration, RTime32 *pRTime32Sent, RTime32 *pRTime32Redeemed, char *pchRecipientAddress, int cRecipientAddressSize ) { return false; }
bool Steam_User_Legacy005::GetGuestPassToRedeemInfo( uint32 nPassIndex, GID_t *pgidGuestPassID, PackageId_t *pnPackageID, RTime32 *pRTime32Created, RTime32 *pRTime32Expiration, RTime32 *pRTime32Sent, RTime32 *pRTime32Redeemed ) { return false; }
bool Steam_User_Legacy005::GetGuestPassToRedeemSenderAddress( uint32 nPassIndex, char* pchSenderAddress, int cSenderAddressSize ) { return false; }
bool Steam_User_Legacy005::GetGuestPassToRedeemSenderName( uint32 nPassIndex, char* pchSenderName, int cSenderNameSize ) { return false; }
void Steam_User_Legacy005::AcknowledgeMessageByGID( const char *pchMessageGID ) { }
bool Steam_User_Legacy005::SetLanguage( const char *pchLanguage ) { return false; }
void Steam_User_Legacy005::TrackAppUsageEvent( CGameID gameID, int eAppUsageEvent, const char *pchExtraInfo ) { real->TrackAppUsageEvent(gameID, eAppUsageEvent, pchExtraInfo); }
void Steam_User_Legacy005::SetAccountName( const char *pchAccountName ) { }
void Steam_User_Legacy005::SetPassword( const char *pchPassword ) { }
void Steam_User_Legacy005::SetAccountCreationTime( RTime32 rt ) { }

HSteamUser Steam_User_Legacy006::GetHSteamUser() { return real->GetHSteamUser(); }
void Steam_User_Legacy006::LogOn( CSteamID steamID ) { real->LogOn(steamID); }
void Steam_User_Legacy006::LogOff() { real->LogOff(); }
bool Steam_User_Legacy006::BLoggedOn() { return real->BLoggedOn(); }
CSteamID Steam_User_Legacy006::GetSteamID() { return real->GetSteamID(); }
bool Steam_User_Legacy006::SetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, const char *pchValue ) { return false; }
bool Steam_User_Legacy006::GetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, char *pchValue, int cbValue ) { return false; }
bool Steam_User_Legacy006::SetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int iValue ) { return false; }
bool Steam_User_Legacy006::GetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int *piValue ) { return false; }
int Steam_User_Legacy006::InitiateGameConnection( void *pBlob, int cbMaxBlob, CSteamID steamID, CGameID gameID, uint32 unIPServer, uint16 usPortServer, bool bSecure ) { return 0; }
void Steam_User_Legacy006::TerminateGameConnection( uint32 unIPServer, uint16 usPortServer ) { real->TerminateGameConnection(unIPServer, usPortServer); }
void Steam_User_Legacy006::TrackAppUsageEvent( CGameID gameID, int eAppUsageEvent, const char *pchExtraInfo ) { real->TrackAppUsageEvent(gameID, eAppUsageEvent, pchExtraInfo); }

HSteamUser Steam_User_Legacy007::GetHSteamUser() { return real->GetHSteamUser(); }
void Steam_User_Legacy007::LogOn( CSteamID steamID ) { real->LogOn(steamID); }
void Steam_User_Legacy007::LogOff() { real->LogOff(); }
bool Steam_User_Legacy007::BLoggedOn() { return real->BLoggedOn(); }
CSteamID Steam_User_Legacy007::GetSteamID() { return real->GetSteamID(); }
bool Steam_User_Legacy007::SetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, const char *pchValue ) { return false; }
bool Steam_User_Legacy007::GetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, char *pchValue, int cbValue ) { return false; }
bool Steam_User_Legacy007::SetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int iValue ) { return false; }
bool Steam_User_Legacy007::GetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int *piValue ) { return false; }
int Steam_User_Legacy007::InitiateGameConnection( void *pBlob, int cbMaxBlob, CSteamID steamID, CGameID gameID, uint32 unIPServer, uint16 usPortServer, bool bSecure, void *pvSteam2GetEncryptionKey, int cbSteam2GetEncryptionKey ) { return 0; }
void Steam_User_Legacy007::TerminateGameConnection( uint32 unIPServer, uint16 usPortServer ) { real->TerminateGameConnection(unIPServer, usPortServer); }
void Steam_User_Legacy007::TrackAppUsageEvent( CGameID gameID, int eAppUsageEvent, const char *pchExtraInfo ) { real->TrackAppUsageEvent(gameID, eAppUsageEvent, pchExtraInfo); }
void Steam_User_Legacy007::RefreshSteam2Login() { real->RefreshSteam2Login(); }

HSteamUser Steam_User_Legacy008::GetHSteamUser() { return real->GetHSteamUser(); }
bool Steam_User_Legacy008::BLoggedOn() { return real->BLoggedOn(); }
CSteamID Steam_User_Legacy008::GetSteamID() { return real->GetSteamID(); }
int Steam_User_Legacy008::InitiateGameConnection( void *pBlob, int cbMaxBlob, CSteamID steamID, CGameID gameID, uint32 unIPServer, uint16 usPortServer, bool bSecure, void *pvSteam2GetEncryptionKey, int cbSteam2GetEncryptionKey ) { return 0; }
void Steam_User_Legacy008::TerminateGameConnection( uint32 unIPServer, uint16 usPortServer ) { real->TerminateGameConnection(unIPServer, usPortServer); }
void Steam_User_Legacy008::TrackAppUsageEvent( CGameID gameID, int eAppUsageEvent, const char *pchExtraInfo ) { real->TrackAppUsageEvent(gameID, eAppUsageEvent, pchExtraInfo); }
void Steam_User_Legacy008::RefreshSteam2Login() { real->RefreshSteam2Login(); }
