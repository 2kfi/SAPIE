#include "steam_remoteplay_legacy.h"

uint32 Steam_RemotePlay_Legacy002::GetSessionCount() { return 0; }
RemotePlaySessionID_t Steam_RemotePlay_Legacy002::GetSessionID( int iSessionIndex ) { return 0; }
CSteamID Steam_RemotePlay_Legacy002::GetSessionSteamID( RemotePlaySessionID_t unSessionID ) { return CSteamID(); }
const char * Steam_RemotePlay_Legacy002::GetSessionClientName( RemotePlaySessionID_t unSessionID ) { return NULL; }
ESteamDeviceFormFactor Steam_RemotePlay_Legacy002::GetSessionClientFormFactor( RemotePlaySessionID_t unSessionID ) { return (ESteamDeviceFormFactor)0; }
bool Steam_RemotePlay_Legacy002::BGetSessionClientResolution( RemotePlaySessionID_t unSessionID, int *pnResolutionX, int *pnResolutionY ) { return false; }
bool Steam_RemotePlay_Legacy002::BStartRemotePlayTogether( bool bShowOverlay ) { return false; }
bool Steam_RemotePlay_Legacy002::BSendRemotePlayTogetherInvite( CSteamID steamIDFriend ) { return false; }

uint32 Steam_RemotePlay_Legacy003::GetSessionCount() { return 0; }
RemotePlaySessionID_t Steam_RemotePlay_Legacy003::GetSessionID( int iSessionIndex ) { return 0; }
CSteamID Steam_RemotePlay_Legacy003::GetSessionSteamID( RemotePlaySessionID_t unSessionID ) { return CSteamID(); }
const char * Steam_RemotePlay_Legacy003::GetSessionClientName( RemotePlaySessionID_t unSessionID ) { return NULL; }
ESteamDeviceFormFactor Steam_RemotePlay_Legacy003::GetSessionClientFormFactor( RemotePlaySessionID_t unSessionID ) { return (ESteamDeviceFormFactor)0; }
bool Steam_RemotePlay_Legacy003::BGetSessionClientResolution( RemotePlaySessionID_t unSessionID, int *pnResolutionX, int *pnResolutionY ) { return false; }
bool Steam_RemotePlay_Legacy003::ShowRemotePlayTogetherUI() { return false; }
bool Steam_RemotePlay_Legacy003::BSendRemotePlayTogetherInvite( CSteamID steamIDFriend ) { return false; }
bool Steam_RemotePlay_Legacy003::BEnableRemotePlayTogetherDirectInput() { return false; }
void Steam_RemotePlay_Legacy003::DisableRemotePlayTogetherDirectInput() {  }
uint32 Steam_RemotePlay_Legacy003::GetInput( RemotePlayInput_t *pInput, uint32 unMaxEvents ) { return 0; }
void Steam_RemotePlay_Legacy003::SetMouseVisibility( RemotePlaySessionID_t unSessionID, bool bVisible ) {  }
void Steam_RemotePlay_Legacy003::SetMousePosition( RemotePlaySessionID_t unSessionID, float flNormalizedX, float flNormalizedY ) {  }
RemotePlayCursorID_t Steam_RemotePlay_Legacy003::CreateMouseCursor( int nWidth, int nHeight, int nHotX, int nHotY, const void *pBGRA, int nPitch ) { return 0; }
void Steam_RemotePlay_Legacy003::SetMouseCursor( RemotePlaySessionID_t unSessionID, RemotePlayCursorID_t unCursorID ) {  }

uint32 Steam_RemotePlay_Legacy004::GetSessionCount() { return 0; }
RemotePlaySessionID_t Steam_RemotePlay_Legacy004::GetSessionID( int iSessionIndex ) { return 0; }
bool Steam_RemotePlay_Legacy004::BSessionRemotePlayTogether( RemotePlaySessionID_t unSessionID ) { return false; }
CSteamID Steam_RemotePlay_Legacy004::GetSessionSteamID( RemotePlaySessionID_t unSessionID ) { return CSteamID(); }
uint32 Steam_RemotePlay_Legacy004::GetSessionGuestID( RemotePlaySessionID_t unSessionID ) { return 0; }
int Steam_RemotePlay_Legacy004::GetSmallSessionAvatar( RemotePlaySessionID_t unSessionID ) { return 0; }
int Steam_RemotePlay_Legacy004::GetMediumSessionAvatar( RemotePlaySessionID_t unSessionID ) { return 0; }
int Steam_RemotePlay_Legacy004::GetLargeSessionAvatar( RemotePlaySessionID_t unSessionID ) { return 0; }
const char * Steam_RemotePlay_Legacy004::GetSessionClientName( RemotePlaySessionID_t unSessionID ) { return NULL; }
ESteamDeviceFormFactor Steam_RemotePlay_Legacy004::GetSessionClientFormFactor( RemotePlaySessionID_t unSessionID ) { return (ESteamDeviceFormFactor)0; }
bool Steam_RemotePlay_Legacy004::BGetSessionClientResolution( RemotePlaySessionID_t unSessionID, int *pnResolutionX, int *pnResolutionY ) { return false; }
bool Steam_RemotePlay_Legacy004::ShowRemotePlayTogetherUI() { return false; }
bool Steam_RemotePlay_Legacy004::BSendRemotePlayTogetherInvite( CSteamID steamIDFriend ) { return false; }
bool Steam_RemotePlay_Legacy004::BEnableRemotePlayTogetherDirectInput() { return false; }
void Steam_RemotePlay_Legacy004::DisableRemotePlayTogetherDirectInput() {  }
uint32 Steam_RemotePlay_Legacy004::GetInput( RemotePlayInput_t *pInput, uint32 unMaxEvents ) { return 0; }
void Steam_RemotePlay_Legacy004::SetMouseVisibility( RemotePlaySessionID_t unSessionID, bool bVisible ) {  }
void Steam_RemotePlay_Legacy004::SetMousePosition( RemotePlaySessionID_t unSessionID, float flNormalizedX, float flNormalizedY ) {  }
RemotePlayCursorID_t Steam_RemotePlay_Legacy004::CreateMouseCursor( int nWidth, int nHeight, int nHotX, int nHotY, const void *pBGRA, int nPitch ) { return 0; }
void Steam_RemotePlay_Legacy004::SetMouseCursor( RemotePlaySessionID_t unSessionID, RemotePlayCursorID_t unCursorID ) {  }
