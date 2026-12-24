#include "steam_apps_legacy.h"

bool Steam_Apps_Legacy009::BIsSubscribed() { return false; }
bool Steam_Apps_Legacy009::BIsLowViolence() { return false; }
bool Steam_Apps_Legacy009::BIsCybercafe() { return false; }
bool Steam_Apps_Legacy009::BIsVACBanned() { return false; }
const char * Steam_Apps_Legacy009::GetCurrentGameLanguage() { return NULL; }
const char * Steam_Apps_Legacy009::GetAvailableGameLanguages() { return NULL; }
bool Steam_Apps_Legacy009::BIsSubscribedApp( AppId_t appID ) { return false; }
bool Steam_Apps_Legacy009::BIsDlcInstalled( AppId_t appID ) { return false; }
uint32 Steam_Apps_Legacy009::GetEarliestPurchaseUnixTime( AppId_t nAppID ) { return 0; }
bool Steam_Apps_Legacy009::BIsSubscribedFromFreeWeekend() { return false; }
int Steam_Apps_Legacy009::GetDLCCount() { return 0; }
bool Steam_Apps_Legacy009::BGetDLCDataByIndex( int iDLC, AppId_t *pAppID, bool *pbAvailable, char *pchName, int cchNameBufferSize ) { return false; }
void Steam_Apps_Legacy009::InstallDLC( AppId_t nAppID ) {  }
void Steam_Apps_Legacy009::UninstallDLC( AppId_t nAppID ) {  }
void Steam_Apps_Legacy009::RequestAppProofOfPurchaseKey( AppId_t nAppID ) {  }
bool Steam_Apps_Legacy009::GetCurrentBetaName( char *pchName, int cchNameBufferSize ) { return false; }
bool Steam_Apps_Legacy009::MarkContentCorrupt( bool bMissingFilesOnly ) { return false; }
uint32 Steam_Apps_Legacy009::GetInstalledDepots( AppId_t appID, DepotId_t *pvecDepots, uint32 cMaxDepots ) { return 0; }
uint32 Steam_Apps_Legacy009::GetAppInstallDir( AppId_t appID, char *pchFolder, uint32 cchFolderBufferSize ) { return 0; }
bool Steam_Apps_Legacy009::BIsAppInstalled( AppId_t appID ) { return false; }
CSteamID Steam_Apps_Legacy009::GetAppOwner() { return CSteamID(); }
const char * Steam_Apps_Legacy009::GetLaunchQueryParam( const char *pchKey ) { return NULL; }
bool Steam_Apps_Legacy009::GetDlcDownloadProgress( AppId_t nAppID, uint64 *punBytesDownloaded, uint64 *punBytesTotal ) { return false; }
int Steam_Apps_Legacy009::GetAppBuildId() { return 0; }
void Steam_Apps_Legacy009::RequestAllProofOfPurchaseKeys() {  }
SteamAPICall_t Steam_Apps_Legacy009::GetFileDetails( const char* pszFileName ) { return k_uAPICallInvalid; }
int Steam_Apps_Legacy009::GetLaunchCommandLine( char *pszCommandLine, int cubCommandLine ) { return 0; }
bool Steam_Apps_Legacy009::BIsSubscribedFromFamilySharing() { return false; }
bool Steam_Apps_Legacy009::BIsTimedTrial( uint32* punSecondsAllowed, uint32* punSecondsPlayed ) { return false; }
bool Steam_Apps_Legacy009::SetDlcContext( AppId_t nAppID ) { return false; }
int Steam_Apps_Legacy009::GetNumBetas( int *pnAvailable, int *pnPrivate ) { return 0; }
bool Steam_Apps_Legacy009::GetBetaInfo( int iBetaIndex, uint32 *punFlags, uint32 *punBuildID, char *pchBetaName, int cchBetaName, char *pchDescription, int cchDescription, uint32 *punLastUpdated ) { return false; }
bool Steam_Apps_Legacy009::SetActiveBeta( const char *pchBetaName ) { return false; }
void Steam_Apps_Legacy009::SetGamePerformanceSetting( EGamePerformanceSetting setting ) {  }
void Steam_Apps_Legacy009::SetGameRenderResolution( uint32 unWidth, uint32 unHeight ) {  }
