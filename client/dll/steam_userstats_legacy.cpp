#include "steam_user_stats.h"
#include "../sdk_includes/steam_api.h"
#include "steam_userstats_legacy.h"

uint32 Steam_UserStats_Legacy001::GetNumStats( CGameID nGameID ) { return 0; }
const char * Steam_UserStats_Legacy001::GetStatName( CGameID nGameID, uint32 iStat ) { return NULL; }
ESteamUserStatType Steam_UserStats_Legacy001::GetStatType( CGameID nGameID, const char *pchName ) { return (ESteamUserStatType)0; }
uint32 Steam_UserStats_Legacy001::GetNumAchievements( CGameID nGameID ) { return 0; }
const char * Steam_UserStats_Legacy001::GetAchievementName( CGameID nGameID, uint32 iAchievement ) { return NULL; }
uint32 Steam_UserStats_Legacy001::GetNumGroupAchievements( CGameID nGameID ) { return 0; }
const char * Steam_UserStats_Legacy001::GetGroupAchievementName( CGameID nGameID, uint32 iAchievement ) { return NULL; }
bool Steam_UserStats_Legacy001::RequestCurrentStats( CGameID nGameID ) { return false; }
bool Steam_UserStats_Legacy001::GetStat( CGameID nGameID, const char *pchName, float *pData ) { return false; }
bool Steam_UserStats_Legacy001::GetStat( CGameID nGameID, const char *pchName, int32 *pData ) { return false; }
bool Steam_UserStats_Legacy001::SetStat( CGameID nGameID, const char *pchName, float fData ) { return false; }
bool Steam_UserStats_Legacy001::SetStat( CGameID nGameID, const char *pchName, int32 nData ) { return false; }
bool Steam_UserStats_Legacy001::UpdateAvgRateStat( CGameID nGameID, const char *pchName, float flCountThisSession, double dSessionLength ) { return false; }
bool Steam_UserStats_Legacy001::GetAchievement( CGameID nGameID, const char *pchName, bool *pbAchieved ) { return false; }
bool Steam_UserStats_Legacy001::GetGroupAchievement( CGameID nGameID, const char *pchName, bool *pbAchieved ) { return false; }
bool Steam_UserStats_Legacy001::SetAchievement( CGameID nGameID, const char *pchName ) { return false; }
bool Steam_UserStats_Legacy001::SetGroupAchievement( CGameID nGameID, const char *pchName ) { return false; }
bool Steam_UserStats_Legacy001::StoreStats( CGameID nGameID ) { return false; }
bool Steam_UserStats_Legacy001::ClearAchievement( CGameID nGameID, const char *pchName ) { return false; }
bool Steam_UserStats_Legacy001::ClearGroupAchievement( CGameID nGameID, const char *pchName ) { return false; }
int Steam_UserStats_Legacy001::GetAchievementIcon( CGameID nGameID, const char *pchName ) { return 0; }
const char * Steam_UserStats_Legacy001::GetAchievementDisplayAttribute( CGameID nGameID, const char *pchName, const char *pchKey ) { return NULL; }

uint32 Steam_UserStats_Legacy002::GetNumStats( CGameID nGameID ) { return 0; }
const char * Steam_UserStats_Legacy002::GetStatName( CGameID nGameID, uint32 iStat ) { return NULL; }
ESteamUserStatType Steam_UserStats_Legacy002::GetStatType( CGameID nGameID, const char *pchName ) { return (ESteamUserStatType)0; }
uint32 Steam_UserStats_Legacy002::GetNumAchievements( CGameID nGameID ) { return 0; }
const char * Steam_UserStats_Legacy002::GetAchievementName( CGameID nGameID, uint32 iAchievement ) { return NULL; }
bool Steam_UserStats_Legacy002::RequestCurrentStats( CGameID nGameID ) { return false; }
bool Steam_UserStats_Legacy002::GetStat( CGameID nGameID, const char *pchName, float *pData ) { return false; }
bool Steam_UserStats_Legacy002::GetStat( CGameID nGameID, const char *pchName, int32 *pData ) { return false; }
bool Steam_UserStats_Legacy002::SetStat( CGameID nGameID, const char *pchName, float fData ) { return false; }
bool Steam_UserStats_Legacy002::SetStat( CGameID nGameID, const char *pchName, int32 nData ) { return false; }
bool Steam_UserStats_Legacy002::UpdateAvgRateStat( CGameID nGameID, const char *pchName, float flCountThisSession, double dSessionLength ) { return false; }
bool Steam_UserStats_Legacy002::GetAchievement( CGameID nGameID, const char *pchName, bool *pbAchieved ) { return false; }
bool Steam_UserStats_Legacy002::SetAchievement( CGameID nGameID, const char *pchName ) { return false; }
bool Steam_UserStats_Legacy002::ClearAchievement( CGameID nGameID, const char *pchName ) { return false; }
bool Steam_UserStats_Legacy002::StoreStats( CGameID nGameID ) { return false; }
int Steam_UserStats_Legacy002::GetAchievementIcon( CGameID nGameID, const char *pchName ) { return 0; }
const char * Steam_UserStats_Legacy002::GetAchievementDisplayAttribute( CGameID nGameID, const char *pchName, const char *pchKey ) { return NULL; }
bool Steam_UserStats_Legacy002::IndicateAchievementProgress( CGameID nGameID, const char *pchName, uint32 nCurProgress, uint32 nMaxProgress ) { return false; }

bool Steam_UserStats_Legacy013::GetStatFloat( const char *pchName, float *pData ) { return false; }
bool Steam_UserStats_Legacy013::GetStatInt32( const char *pchName, int32 *pData ) { return false; }
bool Steam_UserStats_Legacy013::SetStatFloat( const char *pchName, float fData ) { return false; }
bool Steam_UserStats_Legacy013::SetStatInt32( const char *pchName, int32 nData ) { return false; }
bool Steam_UserStats_Legacy013::UpdateAvgRateStat( const char *pchName, float flCountThisSession, double dSessionLength ) { return false; }
bool Steam_UserStats_Legacy013::GetAchievement( const char *pchName, bool *pbAchieved ) { return false; }
bool Steam_UserStats_Legacy013::SetAchievement( const char *pchName ) { return false; }
bool Steam_UserStats_Legacy013::ClearAchievement( const char *pchName ) { return false; }
bool Steam_UserStats_Legacy013::GetAchievementAndUnlockTime( const char *pchName, bool *pbAchieved, uint32 *punUnlockTime ) { return false; }
bool Steam_UserStats_Legacy013::StoreStats() { return false; }
int Steam_UserStats_Legacy013::GetAchievementIcon( const char *pchName ) { return 0; }
const char * Steam_UserStats_Legacy013::GetAchievementDisplayAttribute( const char *pchName, const char *pchKey ) { return NULL; }
bool Steam_UserStats_Legacy013::IndicateAchievementProgress( const char *pchName, uint32 nCurProgress, uint32 nMaxProgress ) { return false; }
uint32 Steam_UserStats_Legacy013::GetNumAchievements() { return 0; }
const char * Steam_UserStats_Legacy013::GetAchievementName( uint32 iAchievement ) { return NULL; }
SteamAPICall_t Steam_UserStats_Legacy013::RequestUserStats( CSteamID steamIDUser ) { return k_uAPICallInvalid; }
bool Steam_UserStats_Legacy013::GetUserStatFloat( CSteamID steamIDUser, const char *pchName, float *pData ) { return false; }
bool Steam_UserStats_Legacy013::GetUserStatInt32( CSteamID steamIDUser, const char *pchName, int32 *pData ) { return false; }
bool Steam_UserStats_Legacy013::GetUserAchievement( CSteamID steamIDUser, const char *pchName, bool *pbAchieved ) { return false; }
bool Steam_UserStats_Legacy013::GetUserAchievementAndUnlockTime( CSteamID steamIDUser, const char *pchName, bool *pbAchieved, uint32 *punUnlockTime ) { return false; }
bool Steam_UserStats_Legacy013::ResetAllStats( bool bAchievementsToo ) { return false; }
SteamAPICall_t Steam_UserStats_Legacy013::FindOrCreateLeaderboard( const char *pchLeaderboardName, ELeaderboardSortMethod eLeaderboardSortMethod, ELeaderboardDisplayType eLeaderboardDisplayType ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UserStats_Legacy013::FindLeaderboard( const char *pchLeaderboardName ) { return k_uAPICallInvalid; }
const char * Steam_UserStats_Legacy013::GetLeaderboardName( SteamLeaderboard_t hSteamLeaderboard ) { return NULL; }
int Steam_UserStats_Legacy013::GetLeaderboardEntryCount( SteamLeaderboard_t hSteamLeaderboard ) { return 0; }
ELeaderboardSortMethod Steam_UserStats_Legacy013::GetLeaderboardSortMethod( SteamLeaderboard_t hSteamLeaderboard ) { return (ELeaderboardSortMethod)0; }
ELeaderboardDisplayType Steam_UserStats_Legacy013::GetLeaderboardDisplayType( SteamLeaderboard_t hSteamLeaderboard ) { return (ELeaderboardDisplayType)0; }
SteamAPICall_t Steam_UserStats_Legacy013::DownloadLeaderboardEntries( SteamLeaderboard_t hSteamLeaderboard, ELeaderboardDataRequest eLeaderboardDataRequest, int nRangeStart, int nRangeEnd ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UserStats_Legacy013::DownloadLeaderboardEntriesForUsers( SteamLeaderboard_t hSteamLeaderboard, CSteamID *prgUsers, int cUsers ) { return k_uAPICallInvalid; }
bool Steam_UserStats_Legacy013::GetDownloadedLeaderboardEntry( SteamLeaderboardEntries_t hSteamLeaderboardEntries, int index, LeaderboardEntry_t *pLeaderboardEntry, int32 *pDetails, int cDetailsMax ) { return false; }
SteamAPICall_t Steam_UserStats_Legacy013::UploadLeaderboardScore( SteamLeaderboard_t hSteamLeaderboard, ELeaderboardUploadScoreMethod eLeaderboardUploadScoreMethod, int32 nScore, const int32 *pScoreDetails, int cScoreDetailsCount ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UserStats_Legacy013::AttachLeaderboardUGC( SteamLeaderboard_t hSteamLeaderboard, UGCHandle_t hUGC ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UserStats_Legacy013::GetNumberOfCurrentPlayers() { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UserStats_Legacy013::RequestGlobalAchievementPercentages() { return k_uAPICallInvalid; }
int Steam_UserStats_Legacy013::GetMostAchievedAchievementInfo( char *pchName, uint32 unNameBufLen, float *pflPercent, bool *pbAchieved ) { return 0; }
int Steam_UserStats_Legacy013::GetNextMostAchievedAchievementInfo( int iIteratorPrevious, char *pchName, uint32 unNameBufLen, float *pflPercent, bool *pbAchieved ) { return 0; }
bool Steam_UserStats_Legacy013::GetAchievementAchievedPercent( const char *pchName, float *pflPercent ) { return false; }
SteamAPICall_t Steam_UserStats_Legacy013::RequestGlobalStats( int nHistoryDays ) { return k_uAPICallInvalid; }
bool Steam_UserStats_Legacy013::GetGlobalStatDouble( const char *pchStatName, double *pData ) { return false; }
bool Steam_UserStats_Legacy013::GetGlobalStatInt64( const char *pchStatName, int64 *pData ) { return false; }
int32 Steam_UserStats_Legacy013::GetGlobalStatHistoryDouble( const char *pchStatName, double *pData, uint32 cubData ) { return 0; }
int32 Steam_UserStats_Legacy013::GetGlobalStatHistoryInt64( const char *pchStatName, int64 *pData, uint32 cubData ) { return 0; }
bool Steam_UserStats_Legacy013::GetAchievementProgressLimitsFloat( const char *pchName, float *pfMinProgress, float *pfMaxProgress ) { return false; }
bool Steam_UserStats_Legacy013::GetAchievementProgressLimitsInt32( const char *pchName, int32 *pnMinProgress, int32 *pnMaxProgress ) { return false; }
