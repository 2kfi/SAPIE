#ifndef ISTEAMREMOTEPLAY004_H
#define ISTEAMREMOTEPLAY004_H
#ifdef STEAM_WIN32
#pragma once
#endif

class ISteamRemotePlay004
{
public:
	virtual uint32 GetSessionCount() = 0;
	virtual RemotePlaySessionID_t GetSessionID( int iSessionIndex ) = 0;
	virtual bool BSessionRemotePlayTogether( RemotePlaySessionID_t unSessionID ) = 0;
	virtual CSteamID GetSessionSteamID( RemotePlaySessionID_t unSessionID ) = 0;
	virtual uint32 GetSessionGuestID( RemotePlaySessionID_t unSessionID ) = 0;
	virtual int GetSmallSessionAvatar( RemotePlaySessionID_t unSessionID ) = 0;
	virtual int GetMediumSessionAvatar( RemotePlaySessionID_t unSessionID ) = 0;
	virtual int GetLargeSessionAvatar( RemotePlaySessionID_t unSessionID ) = 0;
	virtual const char * GetSessionClientName( RemotePlaySessionID_t unSessionID ) = 0;
	virtual ESteamDeviceFormFactor GetSessionClientFormFactor( RemotePlaySessionID_t unSessionID ) = 0;
	virtual bool BGetSessionClientResolution( RemotePlaySessionID_t unSessionID, int *pnResolutionX, int *pnResolutionY ) = 0;
	virtual bool ShowRemotePlayTogetherUI() = 0;
	virtual bool BSendRemotePlayTogetherInvite( CSteamID steamIDFriend ) = 0;
	virtual bool BEnableRemotePlayTogetherDirectInput() = 0;
	virtual void DisableRemotePlayTogetherDirectInput() = 0;
	virtual uint32 GetInput( RemotePlayInput_t *pInput, uint32 unMaxEvents ) = 0;
	virtual void SetMouseVisibility( RemotePlaySessionID_t unSessionID, bool bVisible ) = 0;
	virtual void SetMousePosition( RemotePlaySessionID_t unSessionID, float flNormalizedX, float flNormalizedY ) = 0;
	virtual RemotePlayCursorID_t CreateMouseCursor( int nWidth, int nHeight, int nHotX, int nHotY, const void *pBGRA, int nPitch ) = 0;
	virtual void SetMouseCursor( RemotePlaySessionID_t unSessionID, RemotePlayCursorID_t unCursorID ) = 0;
};
#endif // ISTEAMREMOTEPLAY004_H
