#include "steam_client.h"
#include "../sdk_includes/steam_api.h"
#include "steam_client_legacy.h"

// ---------- helpers ----------

static HSteamUser legacy_connect_user(Steam_Client *real, HSteamPipe &pipe)
{
    if (!pipe) pipe = real->CreateSteamPipe();
    HSteamUser u = real->ConnectToGlobalUser(pipe);
    if (!u) u = real->CreateLocalUser(&pipe);
    return u;
}

HSteamPipe Steam_Client_Legacy001::ensure_pipe() { if (!pipe) pipe = real->CreateSteamPipe(); return pipe; }
HSteamPipe Steam_Client_Legacy002::ensure_pipe() { if (!pipe) pipe = real->CreateSteamPipe(); return pipe; }
HSteamPipe Steam_Client_Legacy003::ensure_pipe() { if (!pipe) pipe = real->CreateSteamPipe(); return pipe; }
HSteamPipe Steam_Client_Legacy004::ensure_pipe() { if (!pipe) pipe = real->CreateSteamPipe(); return pipe; }

// ---------- SteamClient001 ----------
HSteamUser Steam_Client_Legacy001::CreateGlobalInstance() { return legacy_connect_user(real, pipe); }
HSteamUser Steam_Client_Legacy001::ConnectToGlobalInstance() { return legacy_connect_user(real, pipe); }
HSteamUser Steam_Client_Legacy001::CreateLocalInstance() { if (!pipe) pipe = real->CreateSteamPipe(); return real->CreateLocalUser(&pipe); }
void Steam_Client_Legacy001::ReleaseInstance( HSteamUser hSteamUser ) { if (pipe) real->ReleaseUser(pipe, hSteamUser); }
ISteamUser *Steam_Client_Legacy001::GetISteamUser( HSteamUser hSteamUser, const char *pchVersion ) { return real->GetISteamUser(hSteamUser, ensure_pipe(), pchVersion); }
void *Steam_Client_Legacy001::GetIVAC( HSteamUser ) { return NULL; }
bool Steam_Client_Legacy001::BMainLoop( uint64, bool ) { real->RunFrame(); return true; }
void Steam_Client_Legacy001::Test_SetSpew( const char *, int ) {}
void Steam_Client_Legacy001::Test_SetSpewFunc( void * ) {}
void Steam_Client_Legacy001::Test_OverrideIPs( uint32, uint32 ) {}
void Steam_Client_Legacy001::Test_SetServerLoadState( bool, bool ) {}
void Steam_Client_Legacy001::Test_SetStressMode( bool ) {}
int  Steam_Client_Legacy001::Test_GetStatsVConn() { return 0; }

// ---------- SteamClient002 ----------
HSteamUser Steam_Client_Legacy002::CreateGlobalInstance() { return legacy_connect_user(real, pipe); }
HSteamUser Steam_Client_Legacy002::ConnectToGlobalInstance() { return legacy_connect_user(real, pipe); }
HSteamUser Steam_Client_Legacy002::CreateLocalInstance() { if (!pipe) pipe = real->CreateSteamPipe(); return real->CreateLocalUser(&pipe); }
void Steam_Client_Legacy002::ReleaseInstance( HSteamUser hSteamUser ) { if (pipe) real->ReleaseUser(pipe, hSteamUser); }
ISteamUser *Steam_Client_Legacy002::GetISteamUser( HSteamUser hSteamUser, const char *pchVersion ) { return real->GetISteamUser(hSteamUser, ensure_pipe(), pchVersion); }
void *Steam_Client_Legacy002::GetIVAC( HSteamUser ) { return NULL; }
bool Steam_Client_Legacy002::BMainLoop( uint64, bool ) { real->RunFrame(); return true; }
void Steam_Client_Legacy002::Test_SetSpew( const char *, int ) {}
void Steam_Client_Legacy002::Test_SetSpewFunc( void * ) {}
void Steam_Client_Legacy002::Test_OverrideIPs( uint32, uint32 ) {}
void Steam_Client_Legacy002::Test_SetServerLoadState( bool, bool ) {}
void Steam_Client_Legacy002::Test_SetStressMode( bool ) {}
int  Steam_Client_Legacy002::Test_GetStatsVConn() { return 0; }
void Steam_Client_Legacy002::Test_RemoveAllClients() {}

// ---------- SteamClient003 ----------
HSteamUser Steam_Client_Legacy003::CreateGlobalInstance() { return legacy_connect_user(real, pipe); }
HSteamUser Steam_Client_Legacy003::ConnectToGlobalInstance() { return legacy_connect_user(real, pipe); }
HSteamUser Steam_Client_Legacy003::CreateLocalInstance() { if (!pipe) pipe = real->CreateSteamPipe(); return real->CreateLocalUser(&pipe); }
void Steam_Client_Legacy003::ReleaseInstance( HSteamUser hSteamUser ) { if (pipe) real->ReleaseUser(pipe, hSteamUser); }
ISteamUser *Steam_Client_Legacy003::GetISteamUser( HSteamUser hSteamUser, const char *pchVersion ) { return real->GetISteamUser(hSteamUser, ensure_pipe(), pchVersion); }
void *Steam_Client_Legacy003::GetIVAC( HSteamUser ) { return NULL; }
bool Steam_Client_Legacy003::BMainLoop( uint64 ) { real->RunFrame(); return true; }
void Steam_Client_Legacy003::Test_SetSpew( const char *, int ) {}
void Steam_Client_Legacy003::Test_SetSpewFunc( void * ) {}
void Steam_Client_Legacy003::Test_OverrideIPs( uint32, uint32 ) {}
void Steam_Client_Legacy003::Test_SetServerLoadState( bool, bool ) {}
void Steam_Client_Legacy003::Test_SetStressMode( bool ) {}
int  Steam_Client_Legacy003::Test_GetStatsVConn() { return 0; }
void Steam_Client_Legacy003::Test_RemoveAllClients() {}

// ---------- SteamClient004 ----------
HSteamUser Steam_Client_Legacy004::CreateGlobalInstance() { return legacy_connect_user(real, pipe); }
HSteamUser Steam_Client_Legacy004::ConnectToGlobalInstance() { return legacy_connect_user(real, pipe); }
HSteamUser Steam_Client_Legacy004::CreateLocalInstance() { if (!pipe) pipe = real->CreateSteamPipe(); return real->CreateLocalUser(&pipe); }
void Steam_Client_Legacy004::ReleaseInstance( HSteamUser hSteamUser ) { if (pipe) real->ReleaseUser(pipe, hSteamUser); }
ISteamUser *Steam_Client_Legacy004::GetISteamUser( HSteamUser hSteamUser, const char *pchVersion ) { return real->GetISteamUser(hSteamUser, ensure_pipe(), pchVersion); }
void *Steam_Client_Legacy004::GetIVAC( HSteamUser ) { return NULL; }
ISteamGameServer *Steam_Client_Legacy004::GetISteamGameServer( HSteamUser hSteamUser, const char *pchVersion ) { return real->GetISteamGameServer(hSteamUser, ensure_pipe(), pchVersion); }
void Steam_Client_Legacy004::SetLocalIPBinding( uint32 unIP, uint16 usPort ) { real->SetLocalIPBinding(unIP, usPort); }

// ---------- SteamClient005 ----------
HSteamPipe Steam_Client_Legacy005::CreateSteamPipe() { return real->CreateSteamPipe(); }
bool Steam_Client_Legacy005::BReleaseSteamPipe( HSteamPipe hSteamPipe ) { return real->BReleaseSteamPipe(hSteamPipe); }
HSteamUser Steam_Client_Legacy005::CreateGlobalUser( HSteamPipe *phSteamPipe ) { return real->CreateLocalUser(phSteamPipe); }
HSteamUser Steam_Client_Legacy005::ConnectToGlobalUser( HSteamPipe hSteamPipe ) { return real->ConnectToGlobalUser(hSteamPipe); }
HSteamUser Steam_Client_Legacy005::CreateLocalUser( HSteamPipe *phSteamPipe ) { return real->CreateLocalUser(phSteamPipe); }
void Steam_Client_Legacy005::ReleaseUser( HSteamPipe hSteamPipe, HSteamUser hUser ) { real->ReleaseUser(hSteamPipe, hUser); }
ISteamUser *Steam_Client_Legacy005::GetISteamUser( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUser(hSteamUser, hSteamPipe, pchVersion); }
void *Steam_Client_Legacy005::GetIVAC( HSteamUser ) { return NULL; }
ISteamGameServer *Steam_Client_Legacy005::GetISteamGameServer( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamGameServer(hSteamUser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy005::SetLocalIPBinding( uint32 unIP, uint16 usPort ) { real->SetLocalIPBinding(unIP, usPort); }
EUniverse Steam_Client_Legacy005::GetConnectedUniverse() { return k_EUniversePublic; }
const char *Steam_Client_Legacy005::GetUniverseName( EUniverse ) { return "Public"; }
ISteamFriends *Steam_Client_Legacy005::GetISteamFriends( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamFriends(hSteamUser, hSteamPipe, pchVersion); }
bool Steam_Client_Legacy005::BGetCallback( HSteamPipe, CallbackMsg_t *, int * ) { return false; }
void Steam_Client_Legacy005::FreeLastCallback( HSteamPipe ) {}
void Steam_Client_Legacy005::SetEUniverse( EUniverse ) {}

// ---------- SteamClient006 ----------
HSteamPipe Steam_Client_Legacy006::CreateSteamPipe() { return real->CreateSteamPipe(); }
bool Steam_Client_Legacy006::BReleaseSteamPipe( HSteamPipe hSteamPipe ) { return real->BReleaseSteamPipe(hSteamPipe); }
HSteamUser Steam_Client_Legacy006::CreateGlobalUser( HSteamPipe *phSteamPipe ) { return real->CreateLocalUser(phSteamPipe); }
HSteamUser Steam_Client_Legacy006::ConnectToGlobalUser( HSteamPipe hSteamPipe ) { return real->ConnectToGlobalUser(hSteamPipe); }
HSteamUser Steam_Client_Legacy006::CreateLocalUser( HSteamPipe *phSteamPipe ) { return real->CreateLocalUser(phSteamPipe); }
void Steam_Client_Legacy006::ReleaseUser( HSteamPipe hSteamPipe, HSteamUser hUser ) { real->ReleaseUser(hSteamPipe, hUser); }
ISteamUser *Steam_Client_Legacy006::GetISteamUser( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUser(hSteamUser, hSteamPipe, pchVersion); }
void *Steam_Client_Legacy006::GetIVAC( HSteamUser ) { return NULL; }
ISteamGameServer *Steam_Client_Legacy006::GetISteamGameServer( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamGameServer(hSteamUser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy006::SetLocalIPBinding( uint32 unIP, uint16 usPort ) { real->SetLocalIPBinding(unIP, usPort); }
const char *Steam_Client_Legacy006::GetUniverseName( EUniverse ) { return "Public"; }
ISteamFriends *Steam_Client_Legacy006::GetISteamFriends( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamFriends(hSteamUser, hSteamPipe, pchVersion); }
ISteamUtils *Steam_Client_Legacy006::GetISteamUtils( HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUtils(hSteamPipe, pchVersion); }
void *Steam_Client_Legacy006::GetISteamBilling_old( HSteamUser, HSteamPipe, const char * ) { return NULL; }
ISteamMatchmaking *Steam_Client_Legacy006::GetISteamMatchmaking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamMatchmaking(hSteamUser, hSteamPipe, pchVersion); }
ISteamApps *Steam_Client_Legacy006::GetISteamApps( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamApps(hSteamUser, hSteamPipe, pchVersion); }
ISteamContentServer *Steam_Client_Legacy006::GetISteamContentServer( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamContentServer(hSteamUser, hSteamPipe, pchVersion); }
ISteamMasterServerUpdater *Steam_Client_Legacy006::GetISteamMasterServerUpdater( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamMasterServerUpdater(hSteamUser, hSteamPipe, pchVersion); }
ISteamMatchmakingServers *Steam_Client_Legacy006::GetISteamMatchmakingServers( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamMatchmakingServers(hSteamUser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy006::RunFrame() { real->RunFrame(); }
uint32 Steam_Client_Legacy006::GetIPCCallCount() { return real->GetIPCCallCount(); }

// ---------- Steam_Client_Legacy021 ----------
HSteamPipe Steam_Client_Legacy021::CreateSteamPipe(  ) { return real->CreateSteamPipe(); }
bool Steam_Client_Legacy021::BReleaseSteamPipe( HSteamPipe hSteamPipe ) { return real->BReleaseSteamPipe(hSteamPipe); }
HSteamUser Steam_Client_Legacy021::ConnectToGlobalUser( HSteamPipe hSteamPipe ) { return real->ConnectToGlobalUser(hSteamPipe); }
HSteamUser Steam_Client_Legacy021::CreateLocalUser( HSteamPipe *phSteamPipe, EAccountType eAccountType ) { return real->CreateLocalUser(phSteamPipe, eAccountType); }
void Steam_Client_Legacy021::ReleaseUser( HSteamPipe hSteamPipe, HSteamUser hUser ) { real->ReleaseUser(hSteamPipe, hUser); }
ISteamUser * Steam_Client_Legacy021::GetISteamUser( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUser(hSteamUser, hSteamPipe, pchVersion); }
ISteamGameServer * Steam_Client_Legacy021::GetISteamGameServer( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamGameServer(hSteamUser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy021::SetLocalIPBinding( const SteamIPAddress_t &unIP, uint16 usPort ) { real->SetLocalIPBinding(unIP, usPort); }
ISteamFriends * Steam_Client_Legacy021::GetISteamFriends( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamFriends(hSteamUser, hSteamPipe, pchVersion); }
ISteamUtils * Steam_Client_Legacy021::GetISteamUtils( HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUtils(hSteamPipe, pchVersion); }
ISteamMatchmaking * Steam_Client_Legacy021::GetISteamMatchmaking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamMatchmaking(hSteamUser, hSteamPipe, pchVersion); }
ISteamMatchmakingServers * Steam_Client_Legacy021::GetISteamMatchmakingServers( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamMatchmakingServers(hSteamUser, hSteamPipe, pchVersion); }
void * Steam_Client_Legacy021::GetISteamGenericInterface( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamGenericInterface(hSteamUser, hSteamPipe, pchVersion); }
ISteamUserStats * Steam_Client_Legacy021::GetISteamUserStats( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUserStats(hSteamUser, hSteamPipe, pchVersion); }
ISteamGameServerStats * Steam_Client_Legacy021::GetISteamGameServerStats( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamGameServerStats(hSteamuser, hSteamPipe, pchVersion); }
ISteamApps * Steam_Client_Legacy021::GetISteamApps( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamApps(hSteamUser, hSteamPipe, pchVersion); }
ISteamNetworking * Steam_Client_Legacy021::GetISteamNetworking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamNetworking(hSteamUser, hSteamPipe, pchVersion); }
ISteamRemoteStorage * Steam_Client_Legacy021::GetISteamRemoteStorage( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamRemoteStorage(hSteamuser, hSteamPipe, pchVersion); }
ISteamScreenshots * Steam_Client_Legacy021::GetISteamScreenshots( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamScreenshots(hSteamuser, hSteamPipe, pchVersion); }
ISteamGameSearch * Steam_Client_Legacy021::GetISteamGameSearch( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamGameSearch(hSteamuser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy021::RunFrame(  ) { real->RunFrame(); }
uint32 Steam_Client_Legacy021::GetIPCCallCount(  ) { return real->GetIPCCallCount(); }
void Steam_Client_Legacy021::SetWarningMessageHook( SteamAPIWarningMessageHook_t pFunction ) { real->SetWarningMessageHook(pFunction); }
bool Steam_Client_Legacy021::BShutdownIfAllPipesClosed(  ) { return real->BShutdownIfAllPipesClosed(); }
ISteamHTTP * Steam_Client_Legacy021::GetISteamHTTP( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamHTTP(hSteamuser, hSteamPipe, pchVersion); }
ISteamController * Steam_Client_Legacy021::GetISteamController( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamController(hSteamUser, hSteamPipe, pchVersion); }
ISteamUGC * Steam_Client_Legacy021::GetISteamUGC( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUGC(hSteamUser, hSteamPipe, pchVersion); }
ISteamMusic * Steam_Client_Legacy021::GetISteamMusic( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamMusic(hSteamuser, hSteamPipe, pchVersion); }
ISteamMusicRemote * Steam_Client_Legacy021::GetISteamMusicRemote( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamMusicRemote(hSteamuser, hSteamPipe, pchVersion); }
ISteamHTMLSurface * Steam_Client_Legacy021::GetISteamHTMLSurface( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamHTMLSurface(hSteamuser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy021::DEPRECATED_Set_SteamAPI_CPostAPIResultInProcess( void (*pFn)() ) { real->DEPRECATED_Set_SteamAPI_CPostAPIResultInProcess(pFn); }
void Steam_Client_Legacy021::DEPRECATED_Remove_SteamAPI_CPostAPIResultInProcess( void (*pFn)() ) { real->DEPRECATED_Remove_SteamAPI_CPostAPIResultInProcess(pFn); }
void Steam_Client_Legacy021::Set_SteamAPI_CCheckCallbackRegisteredInProcess( SteamAPI_CheckCallbackRegistered_t func ) { real->Set_SteamAPI_CCheckCallbackRegisteredInProcess(func); }
ISteamInventory * Steam_Client_Legacy021::GetISteamInventory( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamInventory(hSteamuser, hSteamPipe, pchVersion); }
ISteamVideo * Steam_Client_Legacy021::GetISteamVideo( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamVideo(hSteamuser, hSteamPipe, pchVersion); }
ISteamParentalSettings * Steam_Client_Legacy021::GetISteamParentalSettings( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamParentalSettings(hSteamuser, hSteamPipe, pchVersion); }
ISteamInput * Steam_Client_Legacy021::GetISteamInput( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamInput(hSteamUser, hSteamPipe, pchVersion); }
ISteamParties * Steam_Client_Legacy021::GetISteamParties( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamParties(hSteamUser, hSteamPipe, pchVersion); }
ISteamRemotePlay * Steam_Client_Legacy021::GetISteamRemotePlay( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamRemotePlay(hSteamUser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy021::DestroyAllInterfaces(  ) { real->DestroyAllInterfaces(); }
// ---------- Steam_Client_Legacy022 ----------
HSteamPipe Steam_Client_Legacy022::CreateSteamPipe(  ) { return real->CreateSteamPipe(); }
bool Steam_Client_Legacy022::BReleaseSteamPipe( HSteamPipe hSteamPipe ) { return real->BReleaseSteamPipe(hSteamPipe); }
HSteamUser Steam_Client_Legacy022::ConnectToGlobalUser( HSteamPipe hSteamPipe ) { return real->ConnectToGlobalUser(hSteamPipe); }
HSteamUser Steam_Client_Legacy022::CreateLocalUser( HSteamPipe *phSteamPipe, EAccountType eAccountType ) { return real->CreateLocalUser(phSteamPipe, eAccountType); }
void Steam_Client_Legacy022::ReleaseUser( HSteamPipe hSteamPipe, HSteamUser hUser ) { real->ReleaseUser(hSteamPipe, hUser); }
ISteamUser * Steam_Client_Legacy022::GetISteamUser( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUser(hSteamUser, hSteamPipe, pchVersion); }
ISteamGameServer * Steam_Client_Legacy022::GetISteamGameServer( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamGameServer(hSteamUser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy022::SetLocalIPBinding( const SteamIPAddress_t &unIP, uint16 usPort ) { real->SetLocalIPBinding(unIP, usPort); }
ISteamFriends * Steam_Client_Legacy022::GetISteamFriends( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamFriends(hSteamUser, hSteamPipe, pchVersion); }
ISteamUtils * Steam_Client_Legacy022::GetISteamUtils( HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUtils(hSteamPipe, pchVersion); }
ISteamMatchmaking * Steam_Client_Legacy022::GetISteamMatchmaking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamMatchmaking(hSteamUser, hSteamPipe, pchVersion); }
ISteamMatchmakingServers * Steam_Client_Legacy022::GetISteamMatchmakingServers( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamMatchmakingServers(hSteamUser, hSteamPipe, pchVersion); }
void * Steam_Client_Legacy022::GetISteamGenericInterface( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamGenericInterface(hSteamUser, hSteamPipe, pchVersion); }
ISteamUserStats * Steam_Client_Legacy022::GetISteamUserStats( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUserStats(hSteamUser, hSteamPipe, pchVersion); }
ISteamGameServerStats * Steam_Client_Legacy022::GetISteamGameServerStats( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamGameServerStats(hSteamuser, hSteamPipe, pchVersion); }
ISteamApps * Steam_Client_Legacy022::GetISteamApps( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamApps(hSteamUser, hSteamPipe, pchVersion); }
ISteamNetworking * Steam_Client_Legacy022::GetISteamNetworking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamNetworking(hSteamUser, hSteamPipe, pchVersion); }
ISteamRemoteStorage * Steam_Client_Legacy022::GetISteamRemoteStorage( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamRemoteStorage(hSteamuser, hSteamPipe, pchVersion); }
ISteamScreenshots * Steam_Client_Legacy022::GetISteamScreenshots( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamScreenshots(hSteamuser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy022::RunFrame(  ) { real->RunFrame(); }
uint32 Steam_Client_Legacy022::GetIPCCallCount(  ) { return real->GetIPCCallCount(); }
void Steam_Client_Legacy022::SetWarningMessageHook( SteamAPIWarningMessageHook_t pFunction ) { real->SetWarningMessageHook(pFunction); }
bool Steam_Client_Legacy022::BShutdownIfAllPipesClosed(  ) { return real->BShutdownIfAllPipesClosed(); }
ISteamHTTP * Steam_Client_Legacy022::GetISteamHTTP( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamHTTP(hSteamuser, hSteamPipe, pchVersion); }
ISteamController * Steam_Client_Legacy022::GetISteamController( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamController(hSteamUser, hSteamPipe, pchVersion); }
ISteamUGC * Steam_Client_Legacy022::GetISteamUGC( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUGC(hSteamUser, hSteamPipe, pchVersion); }
ISteamMusic * Steam_Client_Legacy022::GetISteamMusic( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamMusic(hSteamuser, hSteamPipe, pchVersion); }
ISteamMusicRemote * Steam_Client_Legacy022::GetISteamMusicRemote( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamMusicRemote(hSteamuser, hSteamPipe, pchVersion); }
ISteamHTMLSurface * Steam_Client_Legacy022::GetISteamHTMLSurface( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamHTMLSurface(hSteamuser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy022::DEPRECATED_Set_SteamAPI_CPostAPIResultInProcess( void (*pFn)() ) { real->DEPRECATED_Set_SteamAPI_CPostAPIResultInProcess(pFn); }
void Steam_Client_Legacy022::DEPRECATED_Remove_SteamAPI_CPostAPIResultInProcess( void (*pFn)() ) { real->DEPRECATED_Remove_SteamAPI_CPostAPIResultInProcess(pFn); }
void Steam_Client_Legacy022::Set_SteamAPI_CCheckCallbackRegisteredInProcess( SteamAPI_CheckCallbackRegistered_t func ) { real->Set_SteamAPI_CCheckCallbackRegisteredInProcess(func); }
ISteamInventory * Steam_Client_Legacy022::GetISteamInventory( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamInventory(hSteamuser, hSteamPipe, pchVersion); }
ISteamVideo * Steam_Client_Legacy022::GetISteamVideo( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamVideo(hSteamuser, hSteamPipe, pchVersion); }
ISteamParentalSettings * Steam_Client_Legacy022::GetISteamParentalSettings( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamParentalSettings(hSteamuser, hSteamPipe, pchVersion); }
ISteamInput * Steam_Client_Legacy022::GetISteamInput( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamInput(hSteamUser, hSteamPipe, pchVersion); }
ISteamParties * Steam_Client_Legacy022::GetISteamParties( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamParties(hSteamUser, hSteamPipe, pchVersion); }
ISteamRemotePlay * Steam_Client_Legacy022::GetISteamRemotePlay( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamRemotePlay(hSteamUser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy022::DestroyAllInterfaces(  ) { real->DestroyAllInterfaces(); }
// ---------- Steam_Client_Legacy023 ----------
HSteamPipe Steam_Client_Legacy023::CreateSteamPipe(  ) { return real->CreateSteamPipe(); }
bool Steam_Client_Legacy023::BReleaseSteamPipe( HSteamPipe hSteamPipe ) { return real->BReleaseSteamPipe(hSteamPipe); }
HSteamUser Steam_Client_Legacy023::ConnectToGlobalUser( HSteamPipe hSteamPipe ) { return real->ConnectToGlobalUser(hSteamPipe); }
HSteamUser Steam_Client_Legacy023::CreateLocalUser( HSteamPipe *phSteamPipe, EAccountType eAccountType ) { return real->CreateLocalUser(phSteamPipe, eAccountType); }
void Steam_Client_Legacy023::ReleaseUser( HSteamPipe hSteamPipe, HSteamUser hUser ) { real->ReleaseUser(hSteamPipe, hUser); }
ISteamUser * Steam_Client_Legacy023::GetISteamUser( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUser(hSteamUser, hSteamPipe, pchVersion); }
ISteamGameServer * Steam_Client_Legacy023::GetISteamGameServer( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamGameServer(hSteamUser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy023::SetLocalIPBinding( const SteamIPAddress_t &unIP, uint16 usPort ) { real->SetLocalIPBinding(unIP, usPort); }
ISteamFriends * Steam_Client_Legacy023::GetISteamFriends( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamFriends(hSteamUser, hSteamPipe, pchVersion); }
ISteamUtils * Steam_Client_Legacy023::GetISteamUtils( HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUtils(hSteamPipe, pchVersion); }
ISteamMatchmaking * Steam_Client_Legacy023::GetISteamMatchmaking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamMatchmaking(hSteamUser, hSteamPipe, pchVersion); }
ISteamMatchmakingServers * Steam_Client_Legacy023::GetISteamMatchmakingServers( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamMatchmakingServers(hSteamUser, hSteamPipe, pchVersion); }
void * Steam_Client_Legacy023::GetISteamGenericInterface( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamGenericInterface(hSteamUser, hSteamPipe, pchVersion); }
ISteamUserStats * Steam_Client_Legacy023::GetISteamUserStats( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUserStats(hSteamUser, hSteamPipe, pchVersion); }
ISteamGameServerStats * Steam_Client_Legacy023::GetISteamGameServerStats( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamGameServerStats(hSteamuser, hSteamPipe, pchVersion); }
ISteamApps * Steam_Client_Legacy023::GetISteamApps( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamApps(hSteamUser, hSteamPipe, pchVersion); }
ISteamNetworking * Steam_Client_Legacy023::GetISteamNetworking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamNetworking(hSteamUser, hSteamPipe, pchVersion); }
ISteamRemoteStorage * Steam_Client_Legacy023::GetISteamRemoteStorage( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamRemoteStorage(hSteamuser, hSteamPipe, pchVersion); }
ISteamScreenshots * Steam_Client_Legacy023::GetISteamScreenshots( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamScreenshots(hSteamuser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy023::RunFrame(  ) { real->RunFrame(); }
uint32 Steam_Client_Legacy023::GetIPCCallCount(  ) { return real->GetIPCCallCount(); }
void Steam_Client_Legacy023::SetWarningMessageHook( SteamAPIWarningMessageHook_t pFunction ) { real->SetWarningMessageHook(pFunction); }
bool Steam_Client_Legacy023::BShutdownIfAllPipesClosed(  ) { return real->BShutdownIfAllPipesClosed(); }
ISteamHTTP * Steam_Client_Legacy023::GetISteamHTTP( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamHTTP(hSteamuser, hSteamPipe, pchVersion); }
ISteamController * Steam_Client_Legacy023::GetISteamController( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamController(hSteamUser, hSteamPipe, pchVersion); }
ISteamUGC * Steam_Client_Legacy023::GetISteamUGC( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamUGC(hSteamUser, hSteamPipe, pchVersion); }
ISteamMusic * Steam_Client_Legacy023::GetISteamMusic( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamMusic(hSteamuser, hSteamPipe, pchVersion); }
ISteamHTMLSurface * Steam_Client_Legacy023::GetISteamHTMLSurface( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamHTMLSurface(hSteamuser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy023::DEPRECATED_Set_SteamAPI_CPostAPIResultInProcess( void (*pFn)() ) { real->DEPRECATED_Set_SteamAPI_CPostAPIResultInProcess(pFn); }
void Steam_Client_Legacy023::DEPRECATED_Remove_SteamAPI_CPostAPIResultInProcess( void (*pFn)() ) { real->DEPRECATED_Remove_SteamAPI_CPostAPIResultInProcess(pFn); }
void Steam_Client_Legacy023::Set_SteamAPI_CCheckCallbackRegisteredInProcess( SteamAPI_CheckCallbackRegistered_t func ) { real->Set_SteamAPI_CCheckCallbackRegisteredInProcess(func); }
ISteamInventory * Steam_Client_Legacy023::GetISteamInventory( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamInventory(hSteamuser, hSteamPipe, pchVersion); }
ISteamVideo * Steam_Client_Legacy023::GetISteamVideo( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamVideo(hSteamuser, hSteamPipe, pchVersion); }
ISteamParentalSettings * Steam_Client_Legacy023::GetISteamParentalSettings( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamParentalSettings(hSteamuser, hSteamPipe, pchVersion); }
ISteamInput * Steam_Client_Legacy023::GetISteamInput( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamInput(hSteamUser, hSteamPipe, pchVersion); }
ISteamParties * Steam_Client_Legacy023::GetISteamParties( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamParties(hSteamUser, hSteamPipe, pchVersion); }
ISteamRemotePlay * Steam_Client_Legacy023::GetISteamRemotePlay( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion ) { return real->GetISteamRemotePlay(hSteamUser, hSteamPipe, pchVersion); }
void Steam_Client_Legacy023::DestroyAllInterfaces(  ) { real->DestroyAllInterfaces(); }

