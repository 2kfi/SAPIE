#ifndef ISTEAMREMOTEPLAY002_H
#define ISTEAMREMOTEPLAY002_H
#ifdef STEAM_WIN32
#pragma once
#endif

class ISteamRemotePlay002
{
public:
	virtual uint32 GetSessionCount() = 0;
	virtual RemotePlaySessionID_t GetSessionID( int iSessionIndex ) = 0;
	virtual CSteamID GetSessionSteamID( RemotePlaySessionID_t unSessionID ) = 0;
	virtual const char * GetSessionClientName( RemotePlaySessionID_t unSessionID ) = 0;
	virtual ESteamDeviceFormFactor GetSessionClientFormFactor( RemotePlaySessionID_t unSessionID ) = 0;
	virtual bool BGetSessionClientResolution( RemotePlaySessionID_t unSessionID, int *pnResolutionX, int *pnResolutionY ) = 0;
	virtual bool BStartRemotePlayTogether( bool bShowOverlay ) = 0;
	virtual bool BSendRemotePlayTogetherInvite( CSteamID steamIDFriend ) = 0;
};
#endif // ISTEAMREMOTEPLAY002_H
