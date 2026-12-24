#ifndef SAPIE_APPS_LEGACY_H
#define SAPIE_APPS_LEGACY_H
#include "steam_apps.h"
#include "../sdk_includes/isteamapps009.h"

class Steam_Apps_Legacy009 : public ISteamApps009 {
    Steam_Apps *real;
public:
    explicit Steam_Apps_Legacy009(Steam_Apps *r) : real(r) {}
    bool BIsSubscribed();
    bool BIsLowViolence();
    bool BIsCybercafe();
    bool BIsVACBanned();
    const char * GetCurrentGameLanguage();
    const char * GetAvailableGameLanguages();
    bool BIsSubscribedApp( AppId_t appID );
    bool BIsDlcInstalled( AppId_t appID );
    uint32 GetEarliestPurchaseUnixTime( AppId_t nAppID );
    bool BIsSubscribedFromFreeWeekend();
    int GetDLCCount();
    bool BGetDLCDataByIndex( int iDLC, AppId_t *pAppID, bool *pbAvailable, char *pchName, int cchNameBufferSize );
    void InstallDLC( AppId_t nAppID );
    void UninstallDLC( AppId_t nAppID );
    void RequestAppProofOfPurchaseKey( AppId_t nAppID );
    bool GetCurrentBetaName( char *pchName, int cchNameBufferSize );
    bool MarkContentCorrupt( bool bMissingFilesOnly );
    uint32 GetInstalledDepots( AppId_t appID, DepotId_t *pvecDepots, uint32 cMaxDepots );
    uint32 GetAppInstallDir( AppId_t appID, char *pchFolder, uint32 cchFolderBufferSize );
    bool BIsAppInstalled( AppId_t appID );
    CSteamID GetAppOwner();
    const char * GetLaunchQueryParam( const char *pchKey );
    bool GetDlcDownloadProgress( AppId_t nAppID, uint64 *punBytesDownloaded, uint64 *punBytesTotal );
    int GetAppBuildId();
    void RequestAllProofOfPurchaseKeys();
    SteamAPICall_t GetFileDetails( const char* pszFileName );
    int GetLaunchCommandLine( char *pszCommandLine, int cubCommandLine );
    bool BIsSubscribedFromFamilySharing();
    bool BIsTimedTrial( uint32* punSecondsAllowed, uint32* punSecondsPlayed );
    bool SetDlcContext( AppId_t nAppID );
    int GetNumBetas( int *pnAvailable, int *pnPrivate );
    bool GetBetaInfo( int iBetaIndex, uint32 *punFlags, uint32 *punBuildID, char *pchBetaName, int cchBetaName, char *pchDescription, int cchDescription, uint32 *punLastUpdated );
    bool SetActiveBeta( const char *pchBetaName );
    void SetGamePerformanceSetting( EGamePerformanceSetting setting );
    void SetGameRenderResolution( uint32 unWidth, uint32 unHeight );
};

#endif // SAPIE_APPS_LEGACY_H