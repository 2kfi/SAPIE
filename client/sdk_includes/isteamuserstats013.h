#ifndef ISTEAMUSERSTATS013_H
#define ISTEAMUSERSTATS013_H
#ifdef STEAM_WIN32
#pragma once
#endif

class ISteamUserStats013
{
public:
	virtual bool GetStatFloat( const char *pchName, float *pData ) = 0;
	virtual bool GetStatInt32( const char *pchName, int32 *pData ) = 0;
	virtual bool SetStatFloat( const char *pchName, float fData ) = 0;
	virtual bool SetStatInt32( const char *pchName, int32 nData ) = 0;
	virtual bool UpdateAvgRateStat( const char *pchName, float flCountThisSession, double dSessionLength ) = 0;
	virtual bool GetAchievement( const char *pchName, bool *pbAchieved ) = 0;
	virtual bool SetAchievement( const char *pchName ) = 0;
	virtual bool ClearAchievement( const char *pchName ) = 0;
	virtual bool GetAchievementAndUnlockTime( const char *pchName, bool *pbAchieved, uint32 *punUnlockTime ) = 0;
	virtual bool StoreStats() = 0;
	virtual int GetAchievementIcon( const char *pchName ) = 0;
	virtual const char * GetAchievementDisplayAttribute( const char *pchName, const char *pchKey ) = 0;
	virtual bool IndicateAchievementProgress( const char *pchName, uint32 nCurProgress, uint32 nMaxProgress ) = 0;
	virtual uint32 GetNumAchievements() = 0;
	virtual const char * GetAchievementName( uint32 iAchievement ) = 0;
	virtual SteamAPICall_t RequestUserStats( CSteamID steamIDUser ) = 0;
	virtual bool GetUserStatFloat( CSteamID steamIDUser, const char *pchName, float *pData ) = 0;
	virtual bool GetUserStatInt32( CSteamID steamIDUser, const char *pchName, int32 *pData ) = 0;
	virtual bool GetUserAchievement( CSteamID steamIDUser, const char *pchName, bool *pbAchieved ) = 0;
	virtual bool GetUserAchievementAndUnlockTime( CSteamID steamIDUser, const char *pchName, bool *pbAchieved, uint32 *punUnlockTime ) = 0;
	virtual bool ResetAllStats( bool bAchievementsToo ) = 0;
	virtual SteamAPICall_t FindOrCreateLeaderboard( const char *pchLeaderboardName, ELeaderboardSortMethod eLeaderboardSortMethod, ELeaderboardDisplayType eLeaderboardDisplayType ) = 0;
	virtual SteamAPICall_t FindLeaderboard( const char *pchLeaderboardName ) = 0;
	virtual const char * GetLeaderboardName( SteamLeaderboard_t hSteamLeaderboard ) = 0;
	virtual int GetLeaderboardEntryCount( SteamLeaderboard_t hSteamLeaderboard ) = 0;
	virtual ELeaderboardSortMethod GetLeaderboardSortMethod( SteamLeaderboard_t hSteamLeaderboard ) = 0;
	virtual ELeaderboardDisplayType GetLeaderboardDisplayType( SteamLeaderboard_t hSteamLeaderboard ) = 0;
	virtual SteamAPICall_t DownloadLeaderboardEntries( SteamLeaderboard_t hSteamLeaderboard, ELeaderboardDataRequest eLeaderboardDataRequest, int nRangeStart, int nRangeEnd ) = 0;
	virtual SteamAPICall_t DownloadLeaderboardEntriesForUsers( SteamLeaderboard_t hSteamLeaderboard, CSteamID *prgUsers, int cUsers ) = 0;
	virtual bool GetDownloadedLeaderboardEntry( SteamLeaderboardEntries_t hSteamLeaderboardEntries, int index, LeaderboardEntry_t *pLeaderboardEntry, int32 *pDetails, int cDetailsMax ) = 0;
	virtual SteamAPICall_t UploadLeaderboardScore( SteamLeaderboard_t hSteamLeaderboard, ELeaderboardUploadScoreMethod eLeaderboardUploadScoreMethod, int32 nScore, const int32 *pScoreDetails, int cScoreDetailsCount ) = 0;
	virtual SteamAPICall_t AttachLeaderboardUGC( SteamLeaderboard_t hSteamLeaderboard, UGCHandle_t hUGC ) = 0;
	virtual SteamAPICall_t GetNumberOfCurrentPlayers() = 0;
	virtual SteamAPICall_t RequestGlobalAchievementPercentages() = 0;
	virtual int GetMostAchievedAchievementInfo( char *pchName, uint32 unNameBufLen, float *pflPercent, bool *pbAchieved ) = 0;
	virtual int GetNextMostAchievedAchievementInfo( int iIteratorPrevious, char *pchName, uint32 unNameBufLen, float *pflPercent, bool *pbAchieved ) = 0;
	virtual bool GetAchievementAchievedPercent( const char *pchName, float *pflPercent ) = 0;
	virtual SteamAPICall_t RequestGlobalStats( int nHistoryDays ) = 0;
	virtual bool GetGlobalStatDouble( const char *pchStatName, double *pData ) = 0;
	virtual bool GetGlobalStatInt64( const char *pchStatName, int64 *pData ) = 0;
	virtual int32 GetGlobalStatHistoryDouble( const char *pchStatName, double *pData, uint32 cubData ) = 0;
	virtual int32 GetGlobalStatHistoryInt64( const char *pchStatName, int64 *pData, uint32 cubData ) = 0;
	virtual bool GetAchievementProgressLimitsFloat( const char *pchName, float *pfMinProgress, float *pfMaxProgress ) = 0;
	virtual bool GetAchievementProgressLimitsInt32( const char *pchName, int32 *pnMinProgress, int32 *pnMaxProgress ) = 0;
};
#endif // ISTEAMUSERSTATS013_H
