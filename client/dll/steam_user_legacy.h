#ifndef SAPIE_STEAM_USER_LEGACY_H
#define SAPIE_STEAM_USER_LEGACY_H
class Steam_User;
#include "../sdk_includes/isteamuser001.h"
#include "../sdk_includes/isteamuser008.h"

class Steam_User_Legacy001 : public ISteamUser001 {
    Steam_User *real;
public:
    explicit Steam_User_Legacy001(Steam_User *r) : real(r) {}
    void Init( ICMCallback001 *cmcallback, ISteam2Auth *steam2auth );
    int ProcessCall( int unk );
    void LogOn_old( CSteamID &steamID );
    void LogOff(  );
    bool BLoggedOn(  );
    bool BConnected(  );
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
    void Test_SuspendActivity(  );
    void Test_ResumeActivity(  );
    void Test_SendVACResponse( int nClientGameID, uint8 *pubResponse, int cubResponse );
    void Test_SetFakePrivateIP( uint32 unIPPrivate );
    void Test_SendBigMessage(  );
    bool Test_BBigMessageResponseReceived(  );
    void Test_SetPktLossPct( int nPct );
    void Test_SetForceTCP( bool bForceTCP );
    void Test_Heartbeat(  );
    void Test_FakeDisconnect(  );
    EUniverse Test_GetEUniverse(  );
};

class Steam_User_Legacy008 : public ISteamUser008 {
    Steam_User *real;
public:
    explicit Steam_User_Legacy008(Steam_User *r) : real(r) {}
    HSteamUser GetHSteamUser(  );
    bool BLoggedOn(  );
    CSteamID GetSteamID(  );
    int InitiateGameConnection( void *pBlob, int cbMaxBlob, CSteamID steamID, CGameID gameID, uint32 unIPServer, uint16 usPortServer, bool bSecure, void *pvSteam2GetEncryptionKey, int cbSteam2GetEncryptionKey );
    void TerminateGameConnection( uint32 unIPServer, uint16 usPortServer );
    void TrackAppUsageEvent( CGameID gameID, int eAppUsageEvent, const char *pchExtraInfo );
    void RefreshSteam2Login(  );
};
#endif // SAPIE_STEAM_USER_LEGACY_H
