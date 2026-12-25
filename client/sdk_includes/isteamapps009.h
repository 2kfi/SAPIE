#ifndef ISTEAMAPPS009_H
#define ISTEAMAPPS009_H
#ifdef STEAM_WIN32
#pragma once
#endif

class ISteamApps009
{
public:
	virtual bool BIsSubscribed() = 0;
	virtual bool BIsLowViolence() = 0;
	virtual bool BIsCybercafe() = 0;
	virtual bool BIsVACBanned() = 0;
	virtual const char * GetCurrentGameLanguage() = 0;
	virtual const char * GetAvailableGameLanguages() = 0;
	virtual bool BIsSubscribedApp( AppId_t appID ) = 0;
	virtual bool BIsDlcInstalled( AppId_t appID ) = 0;
	virtual uint32 GetEarliestPurchaseUnixTime( AppId_t nAppID ) = 0;
	virtual bool BIsSubscribedFromFreeWeekend() = 0;
	virtual int GetDLCCount() = 0;
	virtual bool BGetDLCDataByIndex( int iDLC, AppId_t *pAppID, bool *pbAvailable, char *pchName, int cchNameBufferSize ) = 0;
	virtual void InstallDLC( AppId_t nAppID ) = 0;
	virtual void UninstallDLC( AppId_t nAppID ) = 0;
	virtual void RequestAppProofOfPurchaseKey( AppId_t nAppID ) = 0;
	virtual bool GetCurrentBetaName( char *pchName, int cchNameBufferSize ) = 0;
	virtual bool MarkContentCorrupt( bool bMissingFilesOnly ) = 0;
	virtual uint32 GetInstalledDepots( AppId_t appID, DepotId_t *pvecDepots, uint32 cMaxDepots ) = 0;
	virtual uint32 GetAppInstallDir( AppId_t appID, char *pchFolder, uint32 cchFolderBufferSize ) = 0;
	virtual bool BIsAppInstalled( AppId_t appID ) = 0;
	virtual CSteamID GetAppOwner() = 0;
	virtual const char * GetLaunchQueryParam( const char *pchKey ) = 0;
	virtual bool GetDlcDownloadProgress( AppId_t nAppID, uint64 *punBytesDownloaded, uint64 *punBytesTotal ) = 0;
	virtual int GetAppBuildId() = 0;
	virtual void RequestAllProofOfPurchaseKeys() = 0;
	virtual SteamAPICall_t GetFileDetails( const char* pszFileName ) = 0;
	virtual int GetLaunchCommandLine( char *pszCommandLine, int cubCommandLine ) = 0;
	virtual bool BIsSubscribedFromFamilySharing() = 0;
	virtual bool BIsTimedTrial( uint32* punSecondsAllowed, uint32* punSecondsPlayed ) = 0;
	virtual bool SetDlcContext( AppId_t nAppID ) = 0;
	virtual int GetNumBetas( int *pnAvailable, int *pnPrivate ) = 0;
	virtual bool GetBetaInfo( int iBetaIndex, uint32 *punFlags, uint32 *punBuildID, char *pchBetaName, int cchBetaName, char *pchDescription, int cchDescription, uint32 *punLastUpdated ) = 0;
	virtual bool SetActiveBeta( const char *pchBetaName ) = 0;
	virtual void SetGamePerformanceSetting( EGamePerformanceSetting setting ) = 0;
	virtual void SetGameRenderResolution( uint32 unWidth, uint32 unHeight ) = 0;
};
#endif // ISTEAMAPPS009_H
