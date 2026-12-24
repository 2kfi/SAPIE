#include "steam_remoteplay.h"
#include "../sdk_includes/steam_api.h"
#include "steam_remoteplay_legacy.h"

uint32 Steam_RemotePlay_Legacy002::GetSessionCount() { return 0; }
RemotePlaySessionID_t Steam_RemotePlay_Legacy002::GetSessionID( int iSessionIndex ) { (void)iSessionIndex; return 0; }
CSteamID Steam_RemotePlay_Legacy002::GetSessionSteamID( RemotePlaySessionID_t unSessionID ) { (void)unSessionID; return CSteamID(); }
const char * Steam_RemotePlay_Legacy002::GetSessionClientName( RemotePlaySessionID_t unSessionID ) { (void)unSessionID; return ""; }
ESteamDeviceFormFactor Steam_RemotePlay_Legacy002::GetSessionClientFormFactor( RemotePlaySessionID_t unSessionID ) { (void)unSessionID; return k_ESteamDeviceFormFactorUnknown; }
bool Steam_RemotePlay_Legacy002::BGetSessionClientResolution( RemotePlaySessionID_t unSessionID, int *pnResolutionX, int *pnResolutionY ) { (void)unSessionID; if (pnResolutionX) *pnResolutionX = 0; if (pnResolutionY) *pnResolutionY = 0; return false; }
bool Steam_RemotePlay_Legacy002::BStartRemotePlayTogether( bool bShowOverlay ) { (void)bShowOverlay; return false; }
bool Steam_RemotePlay_Legacy002::BSendRemotePlayTogetherInvite( CSteamID steamIDFriend ) { (void)steamIDFriend; return false; }
