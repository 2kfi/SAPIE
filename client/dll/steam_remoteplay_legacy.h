#ifndef SAPIE_REMOTEPLAY_LEGACY_H
#define SAPIE_REMOTEPLAY_LEGACY_H
class Steam_RemotePlay;
#include "../sdk_includes/isteamremoteplay.h"
#include "../sdk_includes/isteamremoteplay002.h"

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
    bool BStartRemotePlayTogether( bool bShowOverlay = false );
    bool BSendRemotePlayTogetherInvite( CSteamID steamIDFriend );
};
#endif // SAPIE_REMOTEPLAY_LEGACY_H
