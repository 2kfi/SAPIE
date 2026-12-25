#include "steam_user.h"
#include "../sdk_includes/steam_api.h"
#include "steam_user_legacy.h"

void Steam_User_Legacy001::Init( ICMCallback001 *cmcallback, ISteam2Auth *steam2auth ) {
    (void)cmcallback;
    (void)steam2auth;

}

int Steam_User_Legacy001::ProcessCall( int unk ) {
    (void)unk;
    return 0;
}

void Steam_User_Legacy001::LogOn_old( CSteamID &steamID ) {
    (void)steamID;

}

void Steam_User_Legacy001::LogOff(  ) {

}

bool Steam_User_Legacy001::BLoggedOn(  ) {
    return false;
}

bool Steam_User_Legacy001::BConnected(  ) {
    return false;
}

int Steam_User_Legacy001::CreateAccount( const char *unk1, uint8 *unk2, uint8 *unk3, const char *unk4, int unk5, uint8 *unk6 ) {
    (void)unk1;
    (void)unk2;
    (void)unk3;
    (void)unk4;
    (void)unk5;
    (void)unk6;
    return 0;
}

bool Steam_User_Legacy001::IsVACBanned( int nGameID ) {
    (void)nGameID;
    return false;
}

bool Steam_User_Legacy001::RequireShowVACBannedMessage( int nGameID ) {
    (void)nGameID;
    return false;
}

void Steam_User_Legacy001::AcknowledgeVACBanning( int nGameID ) {
    (void)nGameID;

}

bool Steam_User_Legacy001::GSSendLogonRequest( CSteamID &steamID ) {
    (void)steamID;
    return false;
}

bool Steam_User_Legacy001::GSSendDisconnect( CSteamID &steamID ) {
    (void)steamID;
    return false;
}

bool Steam_User_Legacy001::GSSendStatusResponse( CSteamID &steamID, int nSecondsConnected, int nSecondsSinceLast ) {
    (void)steamID;
    (void)nSecondsConnected;
    (void)nSecondsSinceLast;
    return false;
}

bool Steam_User_Legacy001::GSSetStatus( int32 nAppIdServed, uint32 unServerFlags, int cPlayers, int cPlayersMax ) {
    (void)nAppIdServed;
    (void)unServerFlags;
    (void)cPlayers;
    (void)cPlayersMax;
    return false;
}

int Steam_User_Legacy001::NClientGameIDAdd( int nGameID ) {
    (void)nGameID;
    return 0;
}

void Steam_User_Legacy001::RemoveClientGame( int nClientGameID ) {
    (void)nClientGameID;

}

void Steam_User_Legacy001::SetClientGameServer( int nClientGameID, uint32 unIPServer, uint16 usPortServer ) {
    (void)nClientGameID;
    (void)unIPServer;
    (void)usPortServer;

}

void Steam_User_Legacy001::Test_SuspendActivity(  ) {

}

void Steam_User_Legacy001::Test_ResumeActivity(  ) {

}

void Steam_User_Legacy001::Test_SendVACResponse( int nClientGameID, uint8 *pubResponse, int cubResponse ) {
    (void)nClientGameID;
    (void)pubResponse;
    (void)cubResponse;

}

void Steam_User_Legacy001::Test_SetFakePrivateIP( uint32 unIPPrivate ) {
    (void)unIPPrivate;

}

void Steam_User_Legacy001::Test_SendBigMessage(  ) {

}

bool Steam_User_Legacy001::Test_BBigMessageResponseReceived(  ) {
    return false;
}

void Steam_User_Legacy001::Test_SetPktLossPct( int nPct ) {
    (void)nPct;

}

void Steam_User_Legacy001::Test_SetForceTCP( bool bForceTCP ) {
    (void)bForceTCP;

}

void Steam_User_Legacy001::Test_Heartbeat(  ) {

}

void Steam_User_Legacy001::Test_FakeDisconnect(  ) {

}

EUniverse Steam_User_Legacy001::Test_GetEUniverse(  ) {
    return (EUniverse)0;
}

HSteamUser Steam_User_Legacy008::GetHSteamUser(  ) {
    return 0;
}

bool Steam_User_Legacy008::BLoggedOn(  ) {
    return false;
}

CSteamID Steam_User_Legacy008::GetSteamID(  ) {
    return CSteamID();
}

int Steam_User_Legacy008::InitiateGameConnection( void *pBlob, int cbMaxBlob, CSteamID steamID, CGameID gameID, uint32 unIPServer, uint16 usPortServer, bool bSecure, void *pvSteam2GetEncryptionKey, int cbSteam2GetEncryptionKey ) {
    (void)pBlob;
    (void)cbMaxBlob;
    (void)steamID;
    (void)gameID;
    (void)unIPServer;
    (void)usPortServer;
    (void)bSecure;
    (void)pvSteam2GetEncryptionKey;
    (void)cbSteam2GetEncryptionKey;
    return 0;
}

void Steam_User_Legacy008::TerminateGameConnection( uint32 unIPServer, uint16 usPortServer ) {
    (void)unIPServer;
    (void)usPortServer;

}

void Steam_User_Legacy008::TrackAppUsageEvent( CGameID gameID, int eAppUsageEvent, const char *pchExtraInfo ) {
    (void)gameID;
    (void)eAppUsageEvent;
    (void)pchExtraInfo;

}

void Steam_User_Legacy008::RefreshSteam2Login(  ) {

}
