#ifndef SAPIE_UTILS_LEGACY_H
#define SAPIE_UTILS_LEGACY_H
#include "steam_utils.h"
#include "../sdk_includes/isteamutils011.h"

class Steam_Utils_Legacy011 : public ISteamUtils011 {
    Steam_Utils *real;
public:
    explicit Steam_Utils_Legacy011(Steam_Utils *r) : real(r) {}
    uint32 GetSecondsSinceAppActive();
    uint32 GetSecondsSinceComputerActive();
    EUniverse GetConnectedUniverse();
    uint32 GetServerRealTime();
    const char * GetIPCountry();
    bool GetImageSize( int iImage, uint32 *pnWidth, uint32 *pnHeight );
    bool GetImageRGBA( int iImage, uint8 *pubDest, int nDestBufferSize );
    uint8 GetCurrentBatteryPower();
    uint32 GetAppID();
    void SetOverlayNotificationPosition( ENotificationPosition eNotificationPosition );
    bool IsAPICallCompleted( SteamAPICall_t hSteamAPICall, bool *pbFailed );
    ESteamAPICallFailure GetAPICallFailureReason( SteamAPICall_t hSteamAPICall );
    bool GetAPICallResult( SteamAPICall_t hSteamAPICall, void *pCallback, int cubCallback, int iCallbackExpected, bool *pbFailed );
    void RunFrame();
    uint32 GetIPCCallCount();
    void SetWarningMessageHook( SteamAPIWarningMessageHook_t pFunction );
    bool IsOverlayEnabled();
    bool BOverlayNeedsPresent();
    SteamAPICall_t CheckFileSignature( const char *szFileName );
    bool ShowGamepadTextInput( EGamepadTextInputMode eInputMode, EGamepadTextInputLineMode eLineInputMode, const char *pchDescription, uint32 unCharMax, const char *pchExistingText );
    uint32 GetEnteredGamepadTextLength();
    bool GetEnteredGamepadTextInput( char *pchText, uint32 cchText );
    const char * GetSteamUILanguage();
    bool IsSteamRunningInVR();
    void SetOverlayNotificationInset( int nHorizontalInset, int nVerticalInset );
    bool IsSteamInBigPictureMode();
    void StartVRDashboard();
    bool IsVRHeadsetStreamingEnabled();
    void SetVRHeadsetStreamingEnabled( bool bEnabled );
    bool IsSteamChinaLauncher();
    bool InitFilterText( uint32 unFilterOptions );
    int FilterText( ETextFilteringContext eContext, CSteamID sourceSteamID, const char *pchInputMessage, char *pchOutFilteredText, uint32 nByteSizeOutFilteredText );
    ESteamIPv6ConnectivityState GetIPv6ConnectivityState( ESteamIPv6ConnectivityProtocol eProtocol );
    bool ShowFloatingGamepadTextInput( EFloatingGamepadTextInputMode eKeyboardMode, int nTextFieldXPosition, int nTextFieldYPosition, int nTextFieldWidth, int nTextFieldHeight );
    void SetGameLauncherMode( bool bLauncherMode );
    bool DismissFloatingGamepadTextInput();
    bool DismissGamepadTextInput();
    ESteamHardwareType IsRunningOnSteamHardware();
    ESteamHardwareDefaultConfig GetSteamHardwareDefaultConfig();
    bool IsRunningUnderProton();
};

#endif // SAPIE_UTILS_LEGACY_H