#ifndef SAPIE_REMOTEPLAY_LEGACY_H
#define SAPIE_REMOTEPLAY_LEGACY_H
#include "steam_remoteplay.h"
#include "../sdk_includes/isteamremoteplay002.h"
#include "../sdk_includes/isteamremoteplay003.h"
#include "../sdk_includes/isteamremoteplay004.h"

class Steam_RemotePlay_Legacy002 : public ISteamRemotePlay002 {
    Steam_RemotePlay *real;
public:
    explicit Steam_RemotePlay_Legacy002(Steam_RemotePlay *r) : real(r) {}
    uint32 GetSessionCount();
    RemotePlaySessionID_t GetSessionID( int iSessionIndex );
    CSteamID GetSessionSteamID( RemotePlaySessionID_t unSessionID );
    const char * GetSessionClientName( RemotePlaySessionID_t unSessionID );
    ESteamDeviceFormFactor GetSessionClientFormFactor( RemotePlaySessionID_t unSessionID );
    bool BGetSessionClientResolution( RemotePlaySessionID_t unSessionID, int *pnResolutionX, int *pnResolutionY );
    bool BStartRemotePlayTogether( bool bShowOverlay );
    bool BSendRemotePlayTogetherInvite( CSteamID steamIDFriend );
};

class Steam_RemotePlay_Legacy003 : public ISteamRemotePlay003 {
    Steam_RemotePlay *real;
public:
    explicit Steam_RemotePlay_Legacy003(Steam_RemotePlay *r) : real(r) {}
    uint32 GetSessionCount();
    RemotePlaySessionID_t GetSessionID( int iSessionIndex );
    CSteamID GetSessionSteamID( RemotePlaySessionID_t unSessionID );
    const char * GetSessionClientName( RemotePlaySessionID_t unSessionID );
    ESteamDeviceFormFactor GetSessionClientFormFactor( RemotePlaySessionID_t unSessionID );
    bool BGetSessionClientResolution( RemotePlaySessionID_t unSessionID, int *pnResolutionX, int *pnResolutionY );
    bool ShowRemotePlayTogetherUI();
    bool BSendRemotePlayTogetherInvite( CSteamID steamIDFriend );
    bool BEnableRemotePlayTogetherDirectInput();
    void DisableRemotePlayTogetherDirectInput();
    uint32 GetInput( RemotePlayInput_t *pInput, uint32 unMaxEvents );
    void SetMouseVisibility( RemotePlaySessionID_t unSessionID, bool bVisible );
    void SetMousePosition( RemotePlaySessionID_t unSessionID, float flNormalizedX, float flNormalizedY );
    RemotePlayCursorID_t CreateMouseCursor( int nWidth, int nHeight, int nHotX, int nHotY, const void *pBGRA, int nPitch );
    void SetMouseCursor( RemotePlaySessionID_t unSessionID, RemotePlayCursorID_t unCursorID );
};

class Steam_RemotePlay_Legacy004 : public ISteamRemotePlay004 {
    Steam_RemotePlay *real;
public:
    explicit Steam_RemotePlay_Legacy004(Steam_RemotePlay *r) : real(r) {}
    uint32 GetSessionCount();
    RemotePlaySessionID_t GetSessionID( int iSessionIndex );
    bool BSessionRemotePlayTogether( RemotePlaySessionID_t unSessionID );
    CSteamID GetSessionSteamID( RemotePlaySessionID_t unSessionID );
    uint32 GetSessionGuestID( RemotePlaySessionID_t unSessionID );
    int GetSmallSessionAvatar( RemotePlaySessionID_t unSessionID );
    int GetMediumSessionAvatar( RemotePlaySessionID_t unSessionID );
    int GetLargeSessionAvatar( RemotePlaySessionID_t unSessionID );
    const char * GetSessionClientName( RemotePlaySessionID_t unSessionID );
    ESteamDeviceFormFactor GetSessionClientFormFactor( RemotePlaySessionID_t unSessionID );
    bool BGetSessionClientResolution( RemotePlaySessionID_t unSessionID, int *pnResolutionX, int *pnResolutionY );
    bool ShowRemotePlayTogetherUI();
    bool BSendRemotePlayTogetherInvite( CSteamID steamIDFriend );
    bool BEnableRemotePlayTogetherDirectInput();
    void DisableRemotePlayTogetherDirectInput();
    uint32 GetInput( RemotePlayInput_t *pInput, uint32 unMaxEvents );
    void SetMouseVisibility( RemotePlaySessionID_t unSessionID, bool bVisible );
    void SetMousePosition( RemotePlaySessionID_t unSessionID, float flNormalizedX, float flNormalizedY );
    RemotePlayCursorID_t CreateMouseCursor( int nWidth, int nHeight, int nHotX, int nHotY, const void *pBGRA, int nPitch );
    void SetMouseCursor( RemotePlaySessionID_t unSessionID, RemotePlayCursorID_t unCursorID );
};

#endif // SAPIE_REMOTEPLAY_LEGACY_H