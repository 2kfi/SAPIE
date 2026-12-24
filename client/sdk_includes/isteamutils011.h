#ifndef ISTEAMUTILS011_H
#define ISTEAMUTILS011_H
#ifdef STEAM_WIN32
#pragma once
#endif

class ISteamUtils011
{
public:
	virtual uint32 GetSecondsSinceAppActive() = 0;
	virtual uint32 GetSecondsSinceComputerActive() = 0;
	virtual EUniverse GetConnectedUniverse() = 0;
	virtual uint32 GetServerRealTime() = 0;
	virtual const char * GetIPCountry() = 0;
	virtual bool GetImageSize( int iImage, uint32 *pnWidth, uint32 *pnHeight ) = 0;
	virtual bool GetImageRGBA( int iImage, uint8 *pubDest, int nDestBufferSize ) = 0;
	virtual uint8 GetCurrentBatteryPower() = 0;
	virtual uint32 GetAppID() = 0;
	virtual void SetOverlayNotificationPosition( ENotificationPosition eNotificationPosition ) = 0;
	virtual bool IsAPICallCompleted( SteamAPICall_t hSteamAPICall, bool *pbFailed ) = 0;
	virtual ESteamAPICallFailure GetAPICallFailureReason( SteamAPICall_t hSteamAPICall ) = 0;
	virtual bool GetAPICallResult( SteamAPICall_t hSteamAPICall, void *pCallback, int cubCallback, int iCallbackExpected, bool *pbFailed ) = 0;
	virtual void RunFrame() = 0;
	virtual uint32 GetIPCCallCount() = 0;
	virtual void SetWarningMessageHook( SteamAPIWarningMessageHook_t pFunction ) = 0;
	virtual bool IsOverlayEnabled() = 0;
	virtual bool BOverlayNeedsPresent() = 0;
	virtual SteamAPICall_t CheckFileSignature( const char *szFileName ) = 0;
	virtual bool ShowGamepadTextInput( EGamepadTextInputMode eInputMode, EGamepadTextInputLineMode eLineInputMode, const char *pchDescription, uint32 unCharMax, const char *pchExistingText ) = 0;
	virtual uint32 GetEnteredGamepadTextLength() = 0;
	virtual bool GetEnteredGamepadTextInput( char *pchText, uint32 cchText ) = 0;
	virtual const char * GetSteamUILanguage() = 0;
	virtual bool IsSteamRunningInVR() = 0;
	virtual void SetOverlayNotificationInset( int nHorizontalInset, int nVerticalInset ) = 0;
	virtual bool IsSteamInBigPictureMode() = 0;
	virtual void StartVRDashboard() = 0;
	virtual bool IsVRHeadsetStreamingEnabled() = 0;
	virtual void SetVRHeadsetStreamingEnabled( bool bEnabled ) = 0;
	virtual bool IsSteamChinaLauncher() = 0;
	virtual bool InitFilterText( uint32 unFilterOptions ) = 0;
	virtual int FilterText( ETextFilteringContext eContext, CSteamID sourceSteamID, const char *pchInputMessage, char *pchOutFilteredText, uint32 nByteSizeOutFilteredText ) = 0;
	virtual ESteamIPv6ConnectivityState GetIPv6ConnectivityState( ESteamIPv6ConnectivityProtocol eProtocol ) = 0;
	virtual bool ShowFloatingGamepadTextInput( EFloatingGamepadTextInputMode eKeyboardMode, int nTextFieldXPosition, int nTextFieldYPosition, int nTextFieldWidth, int nTextFieldHeight ) = 0;
	virtual void SetGameLauncherMode( bool bLauncherMode ) = 0;
	virtual bool DismissFloatingGamepadTextInput() = 0;
	virtual bool DismissGamepadTextInput() = 0;
	virtual ESteamHardwareType IsRunningOnSteamHardware() = 0;
	virtual ESteamHardwareDefaultConfig GetSteamHardwareDefaultConfig() = 0;
	virtual bool IsRunningUnderProton() = 0;
};
#endif // ISTEAMUTILS011_H
