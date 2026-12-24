#ifndef SAPIE_STEAM_CLIENT_LEGACY_H
#define SAPIE_STEAM_CLIENT_LEGACY_H

#include "steam_client.h"
#include "../sdk_includes/isteamclient001.h"
#include "../sdk_includes/isteamclient002.h"
#include "../sdk_includes/isteamclient003.h"
#include "../sdk_includes/isteamclient004.h"
#include "../sdk_includes/isteamclient005.h"
#include "../sdk_includes/isteamclient006.h"
#include "../sdk_includes/isteamclient021.h"
#include "../sdk_includes/isteamclient022.h"
#include "../sdk_includes/isteamclient023.h"

// ABI-correct adapters for old SteamClient interface versions.
// Each class has a single vtable matching the historical SDK layout (see tools/skynet/specs/SteamClient0XX.txt).
// Methods delegate to Steam_Client where semantics match; otherwise safe defaults.

class Steam_Client_Legacy001 : public ISteamClient001 {
    Steam_Client *real;
    HSteamPipe pipe;
public:
    explicit Steam_Client_Legacy001(Steam_Client *r) : real(r), pipe(0) {}
    HSteamPipe ensure_pipe();
    HSteamUser CreateGlobalInstance();
    HSteamUser ConnectToGlobalInstance();
    HSteamUser CreateLocalInstance();
    void ReleaseInstance( HSteamUser hSteamUser );
    ISteamUser *GetISteamUser( HSteamUser hSteamUser, const char *pchVersion );
    void *GetIVAC( HSteamUser hSteamUser );
    bool BMainLoop( uint64 time, bool unk );
    void Test_SetSpew( const char *unk1, int unk2 );
    void Test_SetSpewFunc( void *unk );
    void Test_OverrideIPs( uint32 unIPPublic, uint32 unIPPrivate );
    void Test_SetServerLoadState( bool unk1, bool unk2 );
    void Test_SetStressMode( bool unk );
    int  Test_GetStatsVConn();
};

class Steam_Client_Legacy002 : public ISteamClient002 {
    Steam_Client *real; HSteamPipe pipe;
public:
    explicit Steam_Client_Legacy002(Steam_Client *r) : real(r), pipe(0) {}
    HSteamPipe ensure_pipe();
    HSteamUser CreateGlobalInstance();
    HSteamUser ConnectToGlobalInstance();
    HSteamUser CreateLocalInstance();
    void ReleaseInstance( HSteamUser hSteamUser );
    ISteamUser *GetISteamUser( HSteamUser hSteamUser, const char *pchVersion );
    void *GetIVAC( HSteamUser hSteamUser );
    bool BMainLoop( uint64 time, bool unk );
    void Test_SetSpew( const char *unk1, int unk2 );
    void Test_SetSpewFunc( void *unk );
    void Test_OverrideIPs( uint32 unIPPublic, uint32 unIPPrivate );
    void Test_SetServerLoadState( bool unk1, bool unk2 );
    void Test_SetStressMode( bool unk );
    int  Test_GetStatsVConn();
    void Test_RemoveAllClients();
};

class Steam_Client_Legacy003 : public ISteamClient003 {
    Steam_Client *real; HSteamPipe pipe;
public:
    explicit Steam_Client_Legacy003(Steam_Client *r) : real(r), pipe(0) {}
    HSteamPipe ensure_pipe();
    HSteamUser CreateGlobalInstance();
    HSteamUser ConnectToGlobalInstance();
    HSteamUser CreateLocalInstance();
    void ReleaseInstance( HSteamUser hSteamUser );
    ISteamUser *GetISteamUser( HSteamUser hSteamUser, const char *pchVersion );
    void *GetIVAC( HSteamUser hSteamUser );
    bool BMainLoop( uint64 time );
    void Test_SetSpew( const char *unk1, int unk2 );
    void Test_SetSpewFunc( void *unk );
    void Test_OverrideIPs( uint32 unIPPublic, uint32 unIPPrivate );
    void Test_SetServerLoadState( bool unk1, bool unk2 );
    void Test_SetStressMode( bool unk );
    int  Test_GetStatsVConn();
    void Test_RemoveAllClients();
};

class Steam_Client_Legacy004 : public ISteamClient004 {
    Steam_Client *real; HSteamPipe pipe;
public:
    explicit Steam_Client_Legacy004(Steam_Client *r) : real(r), pipe(0) {}
    HSteamPipe ensure_pipe();
    HSteamUser CreateGlobalInstance();
    HSteamUser ConnectToGlobalInstance();
    HSteamUser CreateLocalInstance();
    void ReleaseInstance( HSteamUser hSteamUser );
    ISteamUser *GetISteamUser( HSteamUser hSteamUser, const char *pchVersion );
    void *GetIVAC( HSteamUser hSteamUser );
    ISteamGameServer *GetISteamGameServer( HSteamUser hSteamUser, const char *pchVersion );
    void SetLocalIPBinding( uint32 unIP, uint16 usPort );
};

class Steam_Client_Legacy005 : public ISteamClient005 {
    Steam_Client *real;
public:
    explicit Steam_Client_Legacy005(Steam_Client *r) : real(r) {}
    HSteamPipe CreateSteamPipe();
    bool BReleaseSteamPipe( HSteamPipe hSteamPipe );
    HSteamUser CreateGlobalUser( HSteamPipe *phSteamPipe );
    HSteamUser ConnectToGlobalUser( HSteamPipe hSteamPipe );
    HSteamUser CreateLocalUser( HSteamPipe *phSteamPipe );
    void ReleaseUser( HSteamPipe hSteamPipe, HSteamUser hUser );
    ISteamUser *GetISteamUser( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    void *GetIVAC( HSteamUser hSteamUser );
    ISteamGameServer *GetISteamGameServer( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    void SetLocalIPBinding( uint32 unIP, uint16 usPort );
    EUniverse GetConnectedUniverse();
    const char *GetUniverseName( EUniverse eUniverse );
    ISteamFriends *GetISteamFriends( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    bool BGetCallback( HSteamPipe hSteamPipe, CallbackMsg_t *pCallbackMsg, int *unk );
    void FreeLastCallback( HSteamPipe hSteamPipe );
    void SetEUniverse( EUniverse universe );
};

class Steam_Client_Legacy006 : public ISteamClient006 {
    Steam_Client *real;
public:
    explicit Steam_Client_Legacy006(Steam_Client *r) : real(r) {}
    HSteamPipe CreateSteamPipe();
    bool BReleaseSteamPipe( HSteamPipe hSteamPipe );
    HSteamUser CreateGlobalUser( HSteamPipe *phSteamPipe );
    HSteamUser ConnectToGlobalUser( HSteamPipe hSteamPipe );
    HSteamUser CreateLocalUser( HSteamPipe *phSteamPipe );
    void ReleaseUser( HSteamPipe hSteamPipe, HSteamUser hUser );
    ISteamUser *GetISteamUser( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    void *GetIVAC( HSteamUser hSteamUser );
    ISteamGameServer *GetISteamGameServer( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    void SetLocalIPBinding( uint32 unIP, uint16 usPort );
    const char *GetUniverseName( EUniverse eUniverse );
    ISteamFriends *GetISteamFriends( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamUtils *GetISteamUtils( HSteamPipe hSteamPipe, const char *pchVersion );
    void *GetISteamBilling_old( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamMatchmaking *GetISteamMatchmaking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamApps *GetISteamApps( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamContentServer *GetISteamContentServer( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamMasterServerUpdater *GetISteamMasterServerUpdater( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamMatchmakingServers *GetISteamMatchmakingServers( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    void RunFrame();
    uint32 GetIPCCallCount();
};

// 021/022/023: same modern pipe API as 020 but different vtable layout (slots removed).
class Steam_Client_Legacy021 : public ISteamClient021 {
    Steam_Client *real;
public:
    explicit Steam_Client_Legacy021(Steam_Client *r) : real(r) {}
    HSteamPipe CreateSteamPipe();
    bool BReleaseSteamPipe( HSteamPipe hSteamPipe );
    HSteamUser ConnectToGlobalUser( HSteamPipe hSteamPipe );
    HSteamUser CreateLocalUser( HSteamPipe *phSteamPipe, EAccountType eAccountType );
    void ReleaseUser( HSteamPipe hSteamPipe, HSteamUser hUser );
    ISteamUser *GetISteamUser( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamGameServer *GetISteamGameServer( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    void SetLocalIPBinding( const SteamIPAddress_t &unIP, uint16 usPort ); 
    ISteamFriends *GetISteamFriends( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamUtils *GetISteamUtils( HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamMatchmaking *GetISteamMatchmaking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamMatchmakingServers *GetISteamMatchmakingServers( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    void *GetISteamGenericInterface( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamUserStats *GetISteamUserStats( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamGameServerStats *GetISteamGameServerStats( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamApps *GetISteamApps( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamNetworking *GetISteamNetworking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamRemoteStorage *GetISteamRemoteStorage( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamScreenshots *GetISteamScreenshots( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamGameSearch *GetISteamGameSearch( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    void RunFrame();
    uint32 GetIPCCallCount();
    void SetWarningMessageHook( SteamAPIWarningMessageHook_t pFunction );
    bool BShutdownIfAllPipesClosed();
    ISteamHTTP *GetISteamHTTP( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamController *GetISteamController( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamUGC *GetISteamUGC( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamMusic *GetISteamMusic( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamMusicRemote *GetISteamMusicRemote( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamHTMLSurface *GetISteamHTMLSurface( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    void DEPRECATED_Set_SteamAPI_CPostAPIResultInProcess( void (*)() );
    void DEPRECATED_Remove_SteamAPI_CPostAPIResultInProcess( void (*)() );
    void Set_SteamAPI_CCheckCallbackRegisteredInProcess( SteamAPI_CheckCallbackRegistered_t func );
    ISteamInventory *GetISteamInventory( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamVideo *GetISteamVideo( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamParentalSettings *GetISteamParentalSettings( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamInput *GetISteamInput( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamParties *GetISteamParties( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamRemotePlay *GetISteamRemotePlay( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    void DestroyAllInterfaces();
};

class Steam_Client_Legacy022 : public ISteamClient022 {
    Steam_Client *real;
public:
    explicit Steam_Client_Legacy022(Steam_Client *r) : real(r) {}
    HSteamPipe CreateSteamPipe();
    bool BReleaseSteamPipe( HSteamPipe hSteamPipe );
    HSteamUser ConnectToGlobalUser( HSteamPipe hSteamPipe );
    HSteamUser CreateLocalUser( HSteamPipe *phSteamPipe, EAccountType eAccountType );
    void ReleaseUser( HSteamPipe hSteamPipe, HSteamUser hUser );
    ISteamUser *GetISteamUser( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamGameServer *GetISteamGameServer( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    void SetLocalIPBinding( const SteamIPAddress_t &unIP, uint16 usPort ); 
    ISteamFriends *GetISteamFriends( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamUtils *GetISteamUtils( HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamMatchmaking *GetISteamMatchmaking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamMatchmakingServers *GetISteamMatchmakingServers( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    void *GetISteamGenericInterface( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamUserStats *GetISteamUserStats( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamGameServerStats *GetISteamGameServerStats( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamApps *GetISteamApps( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamNetworking *GetISteamNetworking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamRemoteStorage *GetISteamRemoteStorage( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamScreenshots *GetISteamScreenshots( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    void RunFrame();
    uint32 GetIPCCallCount();
    void SetWarningMessageHook( SteamAPIWarningMessageHook_t pFunction );
    bool BShutdownIfAllPipesClosed();
    ISteamHTTP *GetISteamHTTP( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamController *GetISteamController( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamUGC *GetISteamUGC( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamMusic *GetISteamMusic( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamMusicRemote *GetISteamMusicRemote( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamHTMLSurface *GetISteamHTMLSurface( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    void DEPRECATED_Set_SteamAPI_CPostAPIResultInProcess( void (*)() );
    void DEPRECATED_Remove_SteamAPI_CPostAPIResultInProcess( void (*)() );
    void Set_SteamAPI_CCheckCallbackRegisteredInProcess( SteamAPI_CheckCallbackRegistered_t func );
    ISteamInventory *GetISteamInventory( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamVideo *GetISteamVideo( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamParentalSettings *GetISteamParentalSettings( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamInput *GetISteamInput( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamParties *GetISteamParties( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamRemotePlay *GetISteamRemotePlay( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    void DestroyAllInterfaces();
};

class Steam_Client_Legacy023 : public ISteamClient023 {
    Steam_Client *real;
public:
    explicit Steam_Client_Legacy023(Steam_Client *r) : real(r) {}
    HSteamPipe CreateSteamPipe();
    bool BReleaseSteamPipe( HSteamPipe hSteamPipe );
    HSteamUser ConnectToGlobalUser( HSteamPipe hSteamPipe );
    HSteamUser CreateLocalUser( HSteamPipe *phSteamPipe, EAccountType eAccountType );
    void ReleaseUser( HSteamPipe hSteamPipe, HSteamUser hUser );
    ISteamUser *GetISteamUser( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamGameServer *GetISteamGameServer( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    void SetLocalIPBinding( const SteamIPAddress_t &unIP, uint16 usPort ); 
    ISteamFriends *GetISteamFriends( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamUtils *GetISteamUtils( HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamMatchmaking *GetISteamMatchmaking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamMatchmakingServers *GetISteamMatchmakingServers( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    void *GetISteamGenericInterface( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamUserStats *GetISteamUserStats( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamGameServerStats *GetISteamGameServerStats( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamApps *GetISteamApps( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamNetworking *GetISteamNetworking( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamRemoteStorage *GetISteamRemoteStorage( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamScreenshots *GetISteamScreenshots( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    void RunFrame();
    uint32 GetIPCCallCount();
    void SetWarningMessageHook( SteamAPIWarningMessageHook_t pFunction );
    bool BShutdownIfAllPipesClosed();
    ISteamHTTP *GetISteamHTTP( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamController *GetISteamController( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamUGC *GetISteamUGC( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamMusic *GetISteamMusic( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamHTMLSurface *GetISteamHTMLSurface( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    void DEPRECATED_Set_SteamAPI_CPostAPIResultInProcess( void (*)() );
    void DEPRECATED_Remove_SteamAPI_CPostAPIResultInProcess( void (*)() );
    void Set_SteamAPI_CCheckCallbackRegisteredInProcess( SteamAPI_CheckCallbackRegistered_t func );
    ISteamInventory *GetISteamInventory( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamVideo *GetISteamVideo( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamParentalSettings *GetISteamParentalSettings( HSteamUser hSteamuser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamInput *GetISteamInput( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamParties *GetISteamParties( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    ISteamRemotePlay *GetISteamRemotePlay( HSteamUser hSteamUser, HSteamPipe hSteamPipe, const char *pchVersion );
    void DestroyAllInterfaces();
};

#endif // SAPIE_STEAM_CLIENT_LEGACY_H
