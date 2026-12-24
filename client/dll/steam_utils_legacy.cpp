#include "steam_utils.h"
#include "../sdk_includes/steam_api.h"
#include "steam_utils_legacy.h"

uint32 Steam_Utils_Legacy011::GetSecondsSinceAppActive() { return 0; }
uint32 Steam_Utils_Legacy011::GetSecondsSinceComputerActive() { return 0; }
EUniverse Steam_Utils_Legacy011::GetConnectedUniverse() { return (EUniverse)0; }
uint32 Steam_Utils_Legacy011::GetServerRealTime() { return 0; }
const char * Steam_Utils_Legacy011::GetIPCountry() { return NULL; }
bool Steam_Utils_Legacy011::GetImageSize( int iImage, uint32 *pnWidth, uint32 *pnHeight ) { return false; }
bool Steam_Utils_Legacy011::GetImageRGBA( int iImage, uint8 *pubDest, int nDestBufferSize ) { return false; }
uint8 Steam_Utils_Legacy011::GetCurrentBatteryPower() { return 0; }
uint32 Steam_Utils_Legacy011::GetAppID() { return 0; }
void Steam_Utils_Legacy011::SetOverlayNotificationPosition( ENotificationPosition eNotificationPosition ) {  }
bool Steam_Utils_Legacy011::IsAPICallCompleted( SteamAPICall_t hSteamAPICall, bool *pbFailed ) { return false; }
ESteamAPICallFailure Steam_Utils_Legacy011::GetAPICallFailureReason( SteamAPICall_t hSteamAPICall ) { return (ESteamAPICallFailure)0; }
bool Steam_Utils_Legacy011::GetAPICallResult( SteamAPICall_t hSteamAPICall, void *pCallback, int cubCallback, int iCallbackExpected, bool *pbFailed ) { return false; }
void Steam_Utils_Legacy011::RunFrame() {  }
uint32 Steam_Utils_Legacy011::GetIPCCallCount() { return 0; }
void Steam_Utils_Legacy011::SetWarningMessageHook( SteamAPIWarningMessageHook_t pFunction ) {  }
bool Steam_Utils_Legacy011::IsOverlayEnabled() { return false; }
bool Steam_Utils_Legacy011::BOverlayNeedsPresent() { return false; }
SteamAPICall_t Steam_Utils_Legacy011::CheckFileSignature( const char *szFileName ) { return k_uAPICallInvalid; }
bool Steam_Utils_Legacy011::ShowGamepadTextInput( EGamepadTextInputMode eInputMode, EGamepadTextInputLineMode eLineInputMode, const char *pchDescription, uint32 unCharMax, const char *pchExistingText ) { return false; }
uint32 Steam_Utils_Legacy011::GetEnteredGamepadTextLength() { return 0; }
bool Steam_Utils_Legacy011::GetEnteredGamepadTextInput( char *pchText, uint32 cchText ) { return false; }
const char * Steam_Utils_Legacy011::GetSteamUILanguage() { return NULL; }
bool Steam_Utils_Legacy011::IsSteamRunningInVR() { return false; }
void Steam_Utils_Legacy011::SetOverlayNotificationInset( int nHorizontalInset, int nVerticalInset ) {  }
bool Steam_Utils_Legacy011::IsSteamInBigPictureMode() { return false; }
void Steam_Utils_Legacy011::StartVRDashboard() {  }
bool Steam_Utils_Legacy011::IsVRHeadsetStreamingEnabled() { return false; }
void Steam_Utils_Legacy011::SetVRHeadsetStreamingEnabled( bool bEnabled ) {  }
bool Steam_Utils_Legacy011::IsSteamChinaLauncher() { return false; }
bool Steam_Utils_Legacy011::InitFilterText( uint32 unFilterOptions ) { return false; }
int Steam_Utils_Legacy011::FilterText( ETextFilteringContext eContext, CSteamID sourceSteamID, const char *pchInputMessage, char *pchOutFilteredText, uint32 nByteSizeOutFilteredText ) { return 0; }
ESteamIPv6ConnectivityState Steam_Utils_Legacy011::GetIPv6ConnectivityState( ESteamIPv6ConnectivityProtocol eProtocol ) { return (ESteamIPv6ConnectivityState)0; }
bool Steam_Utils_Legacy011::ShowFloatingGamepadTextInput( EFloatingGamepadTextInputMode eKeyboardMode, int nTextFieldXPosition, int nTextFieldYPosition, int nTextFieldWidth, int nTextFieldHeight ) { return false; }
void Steam_Utils_Legacy011::SetGameLauncherMode( bool bLauncherMode ) {  }
bool Steam_Utils_Legacy011::DismissFloatingGamepadTextInput() { return false; }
bool Steam_Utils_Legacy011::DismissGamepadTextInput() { return false; }
ESteamHardwareType Steam_Utils_Legacy011::IsRunningOnSteamHardware() { return (ESteamHardwareType)0; }
ESteamHardwareDefaultConfig Steam_Utils_Legacy011::GetSteamHardwareDefaultConfig() { return (ESteamHardwareDefaultConfig)0; }
bool Steam_Utils_Legacy011::IsRunningUnderProton() { return false; }
