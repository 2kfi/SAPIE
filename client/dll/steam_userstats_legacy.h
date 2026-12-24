#ifndef SAPIE_USERSTATS_LEGACY_H
#define SAPIE_USERSTATS_LEGACY_H
#include "steam_user_stats.h"
#include "../sdk_includes/isteamuserstats001.h"
#include "../sdk_includes/isteamuserstats002.h"
#include "../sdk_includes/isteamuserstats013.h"

class Steam_UserStats_Legacy001 : public ISteamUserStats001 {
    Steam_User_Stats *real;
public:
    explicit Steam_UserStats_Legacy001(Steam_User_Stats *r) : real(r) {}
    uint32 GetNumStats( CGameID nGameID );
    const char * GetStatName( CGameID nGameID, uint32 iStat );
    ESteamUserStatType GetStatType( CGameID nGameID, const char *pchName );
    uint32 GetNumAchievements( CGameID nGameID );
    const char * GetAchievementName( CGameID nGameID, uint32 iAchievement );
    uint32 GetNumGroupAchievements( CGameID nGameID );
    const char * GetGroupAchievementName( CGameID nGameID, uint32 iAchievement );
    bool RequestCurrentStats( CGameID nGameID );
    bool GetStat( CGameID nGameID, const char *pchName, float *pData );
    bool GetStat( CGameID nGameID, const char *pchName, int32 *pData );
    bool SetStat( CGameID nGameID, const char *pchName, float fData );
    bool SetStat( CGameID nGameID, const char *pchName, int32 nData );
    bool UpdateAvgRateStat( CGameID nGameID, const char *pchName, float flCountThisSession, double dSessionLength );
    bool GetAchievement( CGameID nGameID, const char *pchName, bool *pbAchieved );
    bool GetGroupAchievement( CGameID nGameID, const char *pchName, bool *pbAchieved );
    bool SetAchievement( CGameID nGameID, const char *pchName );
    bool SetGroupAchievement( CGameID nGameID, const char *pchName );
    bool StoreStats( CGameID nGameID );
    bool ClearAchievement( CGameID nGameID, const char *pchName );
    bool ClearGroupAchievement( CGameID nGameID, const char *pchName );
    int GetAchievementIcon( CGameID nGameID, const char *pchName );
    const char * GetAchievementDisplayAttribute( CGameID nGameID, const char *pchName, const char *pchKey );
};

class Steam_UserStats_Legacy002 : public ISteamUserStats002 {
    Steam_User_Stats *real;
public:
    explicit Steam_UserStats_Legacy002(Steam_User_Stats *r) : real(r) {}
    uint32 GetNumStats( CGameID nGameID );
    const char * GetStatName( CGameID nGameID, uint32 iStat );
    ESteamUserStatType GetStatType( CGameID nGameID, const char *pchName );
    uint32 GetNumAchievements( CGameID nGameID );
    const char * GetAchievementName( CGameID nGameID, uint32 iAchievement );
    bool RequestCurrentStats( CGameID nGameID );
    bool GetStat( CGameID nGameID, const char *pchName, float *pData );
    bool GetStat( CGameID nGameID, const char *pchName, int32 *pData );
    bool SetStat( CGameID nGameID, const char *pchName, float fData );
    bool SetStat( CGameID nGameID, const char *pchName, int32 nData );
    bool UpdateAvgRateStat( CGameID nGameID, const char *pchName, float flCountThisSession, double dSessionLength );
    bool GetAchievement( CGameID nGameID, const char *pchName, bool *pbAchieved );
    bool SetAchievement( CGameID nGameID, const char *pchName );
    bool ClearAchievement( CGameID nGameID, const char *pchName );
    bool StoreStats( CGameID nGameID );
    int GetAchievementIcon( CGameID nGameID, const char *pchName );
    const char * GetAchievementDisplayAttribute( CGameID nGameID, const char *pchName, const char *pchKey );
    bool IndicateAchievementProgress( CGameID nGameID, const char *pchName, uint32 nCurProgress, uint32 nMaxProgress );
};

class Steam_UserStats_Legacy013 : public ISteamUserStats013 {
    Steam_User_Stats *real;
public:
    explicit Steam_UserStats_Legacy013(Steam_User_Stats *r) : real(r) {}
    bool GetStatFloat( const char *pchName, float *pData );
    bool GetStatInt32( const char *pchName, int32 *pData );
    bool SetStatFloat( const char *pchName, float fData );
    bool SetStatInt32( const char *pchName, int32 nData );
    bool UpdateAvgRateStat( const char *pchName, float flCountThisSession, double dSessionLength );
    bool GetAchievement( const char *pchName, bool *pbAchieved );
    bool SetAchievement( const char *pchName );
    bool ClearAchievement( const char *pchName );
    bool GetAchievementAndUnlockTime( const char *pchName, bool *pbAchieved, uint32 *punUnlockTime );
    bool StoreStats();
    int GetAchievementIcon( const char *pchName );
    const char * GetAchievementDisplayAttribute( const char *pchName, const char *pchKey );
    bool IndicateAchievementProgress( const char *pchName, uint32 nCurProgress, uint32 nMaxProgress );
    uint32 GetNumAchievements();
    const char * GetAchievementName( uint32 iAchievement );
    SteamAPICall_t RequestUserStats( CSteamID steamIDUser );
    bool GetUserStatFloat( CSteamID steamIDUser, const char *pchName, float *pData );
    bool GetUserStatInt32( CSteamID steamIDUser, const char *pchName, int32 *pData );
    bool GetUserAchievement( CSteamID steamIDUser, const char *pchName, bool *pbAchieved );
    bool GetUserAchievementAndUnlockTime( CSteamID steamIDUser, const char *pchName, bool *pbAchieved, uint32 *punUnlockTime );
    bool ResetAllStats( bool bAchievementsToo );
    SteamAPICall_t FindOrCreateLeaderboard( const char *pchLeaderboardName, ELeaderboardSortMethod eLeaderboardSortMethod, ELeaderboardDisplayType eLeaderboardDisplayType );
    SteamAPICall_t FindLeaderboard( const char *pchLeaderboardName );
    const char * GetLeaderboardName( SteamLeaderboard_t hSteamLeaderboard );
    int GetLeaderboardEntryCount( SteamLeaderboard_t hSteamLeaderboard );
    ELeaderboardSortMethod GetLeaderboardSortMethod( SteamLeaderboard_t hSteamLeaderboard );
    ELeaderboardDisplayType GetLeaderboardDisplayType( SteamLeaderboard_t hSteamLeaderboard );
    SteamAPICall_t DownloadLeaderboardEntries( SteamLeaderboard_t hSteamLeaderboard, ELeaderboardDataRequest eLeaderboardDataRequest, int nRangeStart, int nRangeEnd );
    SteamAPICall_t DownloadLeaderboardEntriesForUsers( SteamLeaderboard_t hSteamLeaderboard, CSteamID *prgUsers, int cUsers );
    bool GetDownloadedLeaderboardEntry( SteamLeaderboardEntries_t hSteamLeaderboardEntries, int index, LeaderboardEntry_t *pLeaderboardEntry, int32 *pDetails, int cDetailsMax );
    SteamAPICall_t UploadLeaderboardScore( SteamLeaderboard_t hSteamLeaderboard, ELeaderboardUploadScoreMethod eLeaderboardUploadScoreMethod, int32 nScore, const int32 *pScoreDetails, int cScoreDetailsCount );
    SteamAPICall_t AttachLeaderboardUGC( SteamLeaderboard_t hSteamLeaderboard, UGCHandle_t hUGC );
    SteamAPICall_t GetNumberOfCurrentPlayers();
    SteamAPICall_t RequestGlobalAchievementPercentages();
    int GetMostAchievedAchievementInfo( char *pchName, uint32 unNameBufLen, float *pflPercent, bool *pbAchieved );
    int GetNextMostAchievedAchievementInfo( int iIteratorPrevious, char *pchName, uint32 unNameBufLen, float *pflPercent, bool *pbAchieved );
    bool GetAchievementAchievedPercent( const char *pchName, float *pflPercent );
    SteamAPICall_t RequestGlobalStats( int nHistoryDays );
    bool GetGlobalStatDouble( const char *pchStatName, double *pData );
    bool GetGlobalStatInt64( const char *pchStatName, int64 *pData );
    int32 GetGlobalStatHistoryDouble( const char *pchStatName, double *pData, uint32 cubData );
    int32 GetGlobalStatHistoryInt64( const char *pchStatName, int64 *pData, uint32 cubData );
    bool GetAchievementProgressLimitsFloat( const char *pchName, float *pfMinProgress, float *pfMaxProgress );
    bool GetAchievementProgressLimitsInt32( const char *pchName, int32 *pnMinProgress, int32 *pnMaxProgress );
};

#endif // SAPIE_USERSTATS_LEGACY_H