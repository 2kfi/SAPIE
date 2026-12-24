#ifndef SAPIE_STEAM_USER_LEGACY_H
#define SAPIE_STEAM_USER_LEGACY_H
class Steam_User;
#include "../sdk_includes/isteamuser001.h"
#include "../sdk_includes/isteamuser002.h"
#include "../sdk_includes/isteamuser004.h"
#include "../sdk_includes/isteamuser005.h"
#include "../sdk_includes/isteamuser006.h"
#include "../sdk_includes/isteamuser007.h"
#include "../sdk_includes/isteamuser008.h"

class Steam_User_Legacy001 : public ISteamUser001 {
    Steam_User *real;
public:
    explicit Steam_User_Legacy001(Steam_User *r) : real(r) {}
    void Init( ICMCallback001 *cmcallback, ISteam2Auth *steam2auth );
    int ProcessCall( int unk );
    void LogOn_old( CSteamID &steamID );
    void LogOff();
    bool BLoggedOn();
    bool BConnected();
    int CreateAccount( const char *unk1, uint8 *unk2, uint8 *unk3, const char *unk4, int unk5, uint8 *unk6 );
    bool IsVACBanned( int nGameID );
    bool RequireShowVACBannedMessage( int nGameID );
    void AcknowledgeVACBanning( int nGameID );
    bool GSSendLogonRequest( CSteamID &steamID );
    bool GSSendDisconnect( CSteamID &steamID );
    bool GSSendStatusResponse( CSteamID &steamID, int nSecondsConnected, int nSecondsSinceLast );
    bool GSSetStatus( int32 nAppIdServed, uint32 unServerFlags, int cPlayers, int cPlayersMax );
    int NClientGameIDAdd( int nGameID );
    void RemoveClientGame( int nClientGameID );
    void SetClientGameServer( int nClientGameID, uint32 unIPServer, uint16 usPortServer );
    void Test_SuspendActivity();
    void Test_ResumeActivity();
    void Test_SendVACResponse( int nClientGameID, uint8 *pubResponse, int cubResponse );
    void Test_SetFakePrivateIP( uint32 unIPPrivate );
    void Test_SendBigMessage();
    bool Test_BBigMessageResponseReceived();
    void Test_SetPktLossPct( int nPct );
    void Test_SetForceTCP( bool bForceTCP );
    void Test_Heartbeat();
    void Test_FakeDisconnect();
    EUniverse Test_GetEUniverse();
};

class Steam_User_Legacy002 : public ISteamUser002 {
    Steam_User *real;
public:
    explicit Steam_User_Legacy002(Steam_User *r) : real(r) {}
    void Init( ICMCallback *cmcallback, ISteam2Auth *steam2auth );
    int ProcessCall( int unk );
    void LogOn_old( CSteamID &steamID );
    void LogOff();
    bool BLoggedOn();
    ELogonState GetLogonState();
    bool BConnected();
    int CreateAccount( const char *unk1, uint8 *unk2, uint8 *unk3, const char *unk4, int unk5, uint8 *unk6 );
    bool IsVACBanned( int nGameID );
    bool RequireShowVACBannedMessage( int nGameID );
    void AcknowledgeVACBanning( int nGameID );
    bool GSSendLogonRequest( CSteamID &steamID );
    bool GSSendDisconnect( CSteamID &steamID );
    bool GSSendStatusResponse( CSteamID &steamID, int nSecondsConnected, int nSecondsSinceLast );
    bool GSSetStatus( int32 nAppIdServed, uint32 unServerFlags, int cPlayers, int cPlayersMax, int cBotPlayers, int unGamePort, const char *pchServerName, const char *pchGameDir, const char *pchMapName, const char *pchVersion );
    int NClientGameIDAdd( int nGameID );
    void RemoveClientGame( int nClientGameID );
    void SetClientGameServer( int nClientGameID, uint32 unIPServer, uint16 usPortServer );
    void Test_SuspendActivity();
    void Test_ResumeActivity();
    void Test_SendVACResponse( int nClientGameID, uint8 *pubResponse, int cubResponse );
    void Test_SetFakePrivateIP( uint32 unIPPrivate );
    void Test_SendBigMessage();
    bool Test_BBigMessageResponseReceived();
    void Test_SetPktLossPct( int nPct );
    void Test_SetForceTCP( bool bForceTCP );
    void Test_SetMaxUDPConnectionAttempts( int unk1 );
    void Test_Heartbeat();
    void Test_FakeDisconnect();
    EUniverse Test_GetEUniverse();
};

class Steam_User_Legacy004 : public ISteamUser004 {
    Steam_User *real;
public:
    explicit Steam_User_Legacy004(Steam_User *r) : real(r) {}
    HSteamUser GetHSteamUser();
    void LogOn( CSteamID steamID );
    void LogOff();
    bool BLoggedOn();
    ELogonState GetLogonState();
    bool BConnected();
    CSteamID GetSteamID();
    bool IsVACBanned( int nGameID );
    bool RequireShowVACBannedMessage( int nGameID );
    void AcknowledgeVACBanning( int nGameID );
    int NClientGameIDAdd( int nGameID );
    void RemoveClientGame( int nClientGameID );
    void SetClientGameServer( int nClientGameID, uint32 unIPServer, uint16 usPortServer );
    void SetSteam2Ticket( uint8 *pubTicket, int cubTicket );
    void AddServerNetAddress( uint32 unIP, uint16 unPort );
    bool SetEmail( const char *pchEmail );
    int GetSteamGameConnectToken( void *pBlob, int cbMaxBlob );
    bool SetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, const char *pchValue );
    bool GetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, char *pchValue, int cbValue );
    bool SetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int iValue );
    bool GetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int *piValue );
    int InitiateGameConnection( void *pBlob, int cbMaxBlob, CSteamID steamID, int nGameAppID, uint32 unIPServer, uint16 usPortServer, bool bSecure );
    void TerminateGameConnection( uint32 unIPServer, uint16 usPortServer );
    void SetSelfAsPrimaryChatDestination();
    bool IsPrimaryChatDestination();
    void RequestLegacyCDKey( uint32 iAppID );
};

class Steam_User_Legacy005 : public ISteamUser005 {
    Steam_User *real;
public:
    explicit Steam_User_Legacy005(Steam_User *r) : real(r) {}
    HSteamUser GetHSteamUser();
    void LogOn( CSteamID steamID );
    void LogOff();
    bool BLoggedOn();
    ELogonState GetLogonState();
    bool BConnected();
    CSteamID GetSteamID();
    bool IsVACBanned( int nGameID );
    bool RequireShowVACBannedMessage( int nAppID );
    void AcknowledgeVACBanning( int nAppID );
    void SetSteam2Ticket( uint8 *pubTicket, int cubTicket );
    void AddServerNetAddress( uint32 unIP, uint16 unPort );
    bool SetEmail( const char *pchEmail );
    bool SetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, const char *pchValue );
    bool GetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, char *pchValue, int cbValue );
    bool SetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int iValue );
    bool GetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int *piValue );
    int InitiateGameConnection( void *pBlob, int cbMaxBlob, CSteamID steamID, CGameID gameID, uint32 unIPServer, uint16 usPortServer, bool bSecure );
    void TerminateGameConnection( uint32 unIPServer, uint16 usPortServer );
    void SetSelfAsPrimaryChatDestination();
    bool IsPrimaryChatDestination();
    void RequestLegacyCDKey( uint32 nAppID );
    bool SendGuestPassByEmail( const char *pchEmailAccount, GID_t gidGuestPassID, bool bResending );
    bool SendGuestPassByAccountID( uint32 uAccountID, GID_t gidGuestPassID, bool bResending );
    bool AckGuestPass( const char *pchGuestPassCode );
    bool RedeemGuestPass( const char *pchGuestPassCode );
    uint32 GetGuestPassToGiveCount();
    uint32 GetGuestPassToRedeemCount();
    RTime32 GetGuestPassLastUpdateTime();
    bool GetGuestPassToGiveInfo( uint32 nPassIndex, GID_t *pgidGuestPassID, PackageId_t *pnPackageID, RTime32 *pRTime32Created, RTime32 *pRTime32Expiration, RTime32 *pRTime32Sent, RTime32 *pRTime32Redeemed, char *pchRecipientAddress, int cRecipientAddressSize );
    bool GetGuestPassToRedeemInfo( uint32 nPassIndex, GID_t *pgidGuestPassID, PackageId_t *pnPackageID, RTime32 *pRTime32Created, RTime32 *pRTime32Expiration, RTime32 *pRTime32Sent, RTime32 *pRTime32Redeemed );
    bool GetGuestPassToRedeemSenderAddress( uint32 nPassIndex, char* pchSenderAddress, int cSenderAddressSize );
    bool GetGuestPassToRedeemSenderName( uint32 nPassIndex, char* pchSenderName, int cSenderNameSize );
    void AcknowledgeMessageByGID( const char *pchMessageGID );
    bool SetLanguage( const char *pchLanguage );
    void TrackAppUsageEvent( CGameID gameID, int eAppUsageEvent, const char *pchExtraInfo );
    void SetAccountName( const char *pchAccountName );
    void SetPassword( const char *pchPassword );
    void SetAccountCreationTime( RTime32 rt );
};

class Steam_User_Legacy006 : public ISteamUser006 {
    Steam_User *real;
public:
    explicit Steam_User_Legacy006(Steam_User *r) : real(r) {}
    HSteamUser GetHSteamUser();
    void LogOn( CSteamID steamID );
    void LogOff();
    bool BLoggedOn();
    CSteamID GetSteamID();
    bool SetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, const char *pchValue );
    bool GetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, char *pchValue, int cbValue );
    bool SetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int iValue );
    bool GetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int *piValue );
    int InitiateGameConnection( void *pBlob, int cbMaxBlob, CSteamID steamID, CGameID gameID, uint32 unIPServer, uint16 usPortServer, bool bSecure );
    void TerminateGameConnection( uint32 unIPServer, uint16 usPortServer );
    void TrackAppUsageEvent( CGameID gameID, int eAppUsageEvent, const char *pchExtraInfo );
};

class Steam_User_Legacy007 : public ISteamUser007 {
    Steam_User *real;
public:
    explicit Steam_User_Legacy007(Steam_User *r) : real(r) {}
    HSteamUser GetHSteamUser();
    void LogOn( CSteamID steamID );
    void LogOff();
    bool BLoggedOn();
    CSteamID GetSteamID();
    bool SetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, const char *pchValue );
    bool GetRegistryString( ERegistrySubTree eRegistrySubTree, const char *pchKey, char *pchValue, int cbValue );
    bool SetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int iValue );
    bool GetRegistryInt( ERegistrySubTree eRegistrySubTree, const char *pchKey, int *piValue );
    int InitiateGameConnection( void *pBlob, int cbMaxBlob, CSteamID steamID, CGameID gameID, uint32 unIPServer, uint16 usPortServer, bool bSecure, void *pvSteam2GetEncryptionKey, int cbSteam2GetEncryptionKey );
    void TerminateGameConnection( uint32 unIPServer, uint16 usPortServer );
    void TrackAppUsageEvent( CGameID gameID, int eAppUsageEvent, const char *pchExtraInfo );
    void RefreshSteam2Login();
};

class Steam_User_Legacy008 : public ISteamUser008 {
    Steam_User *real;
public:
    explicit Steam_User_Legacy008(Steam_User *r) : real(r) {}
    HSteamUser GetHSteamUser();
    bool BLoggedOn();
    CSteamID GetSteamID();
    int InitiateGameConnection( void *pBlob, int cbMaxBlob, CSteamID steamID, CGameID gameID, uint32 unIPServer, uint16 usPortServer, bool bSecure, void *pvSteam2GetEncryptionKey, int cbSteam2GetEncryptionKey );
    void TerminateGameConnection( uint32 unIPServer, uint16 usPortServer );
    void TrackAppUsageEvent( CGameID gameID, int eAppUsageEvent, const char *pchExtraInfo );
    void RefreshSteam2Login();
};

#endif // SAPIE_STEAM_USER_LEGACY_H
