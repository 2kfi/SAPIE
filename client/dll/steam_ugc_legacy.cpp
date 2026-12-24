#include "steam_ugc.h"
#include "../sdk_includes/steam_api.h"
#include "steam_ugc_legacy.h"

UGCQueryHandle_t Steam_UGC_Legacy011::CreateQueryUserUGCRequest( AccountID_t unAccountID, EUserUGCList eListType, EUGCMatchingUGCType eMatchingUGCType, EUserUGCListSortOrder eSortOrder, AppId_t nCreatorAppID, AppId_t nConsumerAppID, uint32 unPage ) { return 0; }
UGCQueryHandle_t Steam_UGC_Legacy011::CreateQueryAllUGCRequest( EUGCQuery eQueryType, EUGCMatchingUGCType eMatchingeMatchingUGCTypeFileType, AppId_t nCreatorAppID, AppId_t nConsumerAppID, const char *pchCursor ) { return 0; }
UGCQueryHandle_t Steam_UGC_Legacy011::CreateQueryUGCDetailsRequest( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return 0; }
SteamAPICall_t Steam_UGC_Legacy011::SendQueryUGCRequest( UGCQueryHandle_t handle ) { return k_uAPICallInvalid; }
bool Steam_UGC_Legacy011::GetQueryUGCResult_old( UGCQueryHandle_t handle, uint32 index, SteamUGCDetails_t *pDetails ) { return false; }
bool Steam_UGC_Legacy011::GetQueryUGCPreviewURL( UGCQueryHandle_t handle, uint32 index, char *pchURL, uint32 cchURLSize ) { return false; }
bool Steam_UGC_Legacy011::GetQueryUGCMetadata( UGCQueryHandle_t handle, uint32 index, char *pchMetadata, uint32 cchMetadatasize ) { return false; }
bool Steam_UGC_Legacy011::GetQueryUGCChildren( UGCQueryHandle_t handle, uint32 index, PublishedFileId_t* pvecPublishedFileID, uint32 cMaxEntries ) { return false; }
bool Steam_UGC_Legacy011::GetQueryUGCStatistic( UGCQueryHandle_t handle, uint32 index, EItemStatistic eStatType, uint64 *pStatValue ) { return false; }
uint32 Steam_UGC_Legacy011::GetQueryUGCNumAdditionalPreviews( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy011::GetQueryUGCAdditionalPreview( UGCQueryHandle_t handle, uint32 index, uint32 previewIndex, char *pchURLOrVideoID, uint32 cchURLSize, char *pchOriginalFileName, uint32 cchOriginalFileNameSize, EItemPreviewType *pPreviewType ) { return false; }
uint32 Steam_UGC_Legacy011::GetQueryUGCNumKeyValueTags( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy011::GetQueryUGCKeyValueTag( UGCQueryHandle_t handle, uint32 index, uint32 keyValueTagIndex, char *pchKey, uint32 cchKeySize, char *pchValue, uint32 cchValueSize ) { return false; }
bool Steam_UGC_Legacy011::ReleaseQueryUGCRequest( UGCQueryHandle_t handle ) { return false; }
bool Steam_UGC_Legacy011::AddRequiredTag( UGCQueryHandle_t handle, const char *pTagName ) { return false; }
bool Steam_UGC_Legacy011::AddExcludedTag( UGCQueryHandle_t handle, const char *pTagName ) { return false; }
bool Steam_UGC_Legacy011::SetReturnOnlyIDs( UGCQueryHandle_t handle, bool bReturnOnlyIDs ) { return false; }
bool Steam_UGC_Legacy011::SetReturnKeyValueTags( UGCQueryHandle_t handle, bool bReturnKeyValueTags ) { return false; }
bool Steam_UGC_Legacy011::SetReturnLongDescription( UGCQueryHandle_t handle, bool bReturnLongDescription ) { return false; }
bool Steam_UGC_Legacy011::SetReturnMetadata( UGCQueryHandle_t handle, bool bReturnMetadata ) { return false; }
bool Steam_UGC_Legacy011::SetReturnChildren( UGCQueryHandle_t handle, bool bReturnChildren ) { return false; }
bool Steam_UGC_Legacy011::SetReturnAdditionalPreviews( UGCQueryHandle_t handle, bool bReturnAdditionalPreviews ) { return false; }
bool Steam_UGC_Legacy011::SetReturnTotalOnly( UGCQueryHandle_t handle, bool bReturnTotalOnly ) { return false; }
bool Steam_UGC_Legacy011::SetReturnPlaytimeStats( UGCQueryHandle_t handle, uint32 unDays ) { return false; }
bool Steam_UGC_Legacy011::SetLanguage( UGCQueryHandle_t handle, const char *pchLanguage ) { return false; }
bool Steam_UGC_Legacy011::SetAllowCachedResponse( UGCQueryHandle_t handle, uint32 unMaxAgeSeconds ) { return false; }
bool Steam_UGC_Legacy011::SetCloudFileNameFilter( UGCQueryHandle_t handle, const char *pMatchCloudFileName ) { return false; }
bool Steam_UGC_Legacy011::SetMatchAnyTag( UGCQueryHandle_t handle, bool bMatchAnyTag ) { return false; }
bool Steam_UGC_Legacy011::SetSearchText( UGCQueryHandle_t handle, const char *pSearchText ) { return false; }
bool Steam_UGC_Legacy011::SetRankedByTrendDays( UGCQueryHandle_t handle, uint32 unDays ) { return false; }
bool Steam_UGC_Legacy011::AddRequiredKeyValueTag( UGCQueryHandle_t handle, const char *pKey, const char *pValue ) { return false; }
SteamAPICall_t Steam_UGC_Legacy011::RequestUGCDetails_old( PublishedFileId_t nPublishedFileID, uint32 unMaxAgeSeconds ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy011::CreateItem( AppId_t nConsumerAppId, EWorkshopFileType eFileType ) { return k_uAPICallInvalid; }
UGCUpdateHandle_t Steam_UGC_Legacy011::StartItemUpdate( AppId_t nConsumerAppId, PublishedFileId_t nPublishedFileID ) { return 0; }
bool Steam_UGC_Legacy011::SetItemTitle( UGCUpdateHandle_t handle, const char *pchTitle ) { return false; }
bool Steam_UGC_Legacy011::SetItemDescription( UGCUpdateHandle_t handle, const char *pchDescription ) { return false; }
bool Steam_UGC_Legacy011::SetItemUpdateLanguage( UGCUpdateHandle_t handle, const char *pchLanguage ) { return false; }
bool Steam_UGC_Legacy011::SetItemMetadata( UGCUpdateHandle_t handle, const char *pchMetaData ) { return false; }
bool Steam_UGC_Legacy011::SetItemVisibility( UGCUpdateHandle_t handle, ERemoteStoragePublishedFileVisibility eVisibility ) { return false; }
bool Steam_UGC_Legacy011::SetItemTags( UGCUpdateHandle_t updateHandle, const SteamParamStringArray_t *pTags ) { return false; }
bool Steam_UGC_Legacy011::SetItemContent( UGCUpdateHandle_t handle, const char *pszContentFolder ) { return false; }
bool Steam_UGC_Legacy011::SetItemPreview( UGCUpdateHandle_t handle, const char *pszPreviewFile ) { return false; }
bool Steam_UGC_Legacy011::SetAllowLegacyUpload( UGCUpdateHandle_t handle, bool bAllowLegacyUpload ) { return false; }
bool Steam_UGC_Legacy011::RemoveItemKeyValueTags( UGCUpdateHandle_t handle, const char *pchKey ) { return false; }
bool Steam_UGC_Legacy011::AddItemKeyValueTag( UGCUpdateHandle_t handle, const char *pchKey, const char *pchValue ) { return false; }
bool Steam_UGC_Legacy011::AddItemPreviewFile( UGCUpdateHandle_t handle, const char *pszPreviewFile, EItemPreviewType type ) { return false; }
bool Steam_UGC_Legacy011::AddItemPreviewVideo( UGCUpdateHandle_t handle, const char *pszVideoID ) { return false; }
bool Steam_UGC_Legacy011::UpdateItemPreviewFile( UGCUpdateHandle_t handle, uint32 index, const char *pszPreviewFile ) { return false; }
bool Steam_UGC_Legacy011::UpdateItemPreviewVideo( UGCUpdateHandle_t handle, uint32 index, const char *pszVideoID ) { return false; }
bool Steam_UGC_Legacy011::RemoveItemPreview( UGCUpdateHandle_t handle, uint32 index ) { return false; }
SteamAPICall_t Steam_UGC_Legacy011::SubmitItemUpdate( UGCUpdateHandle_t handle, const char *pchChangeNote ) { return k_uAPICallInvalid; }
EItemUpdateStatus Steam_UGC_Legacy011::GetItemUpdateProgress( UGCUpdateHandle_t handle, uint64 *punBytesProcessed, uint64* punBytesTotal ) { return (EItemUpdateStatus)0; }
SteamAPICall_t Steam_UGC_Legacy011::SetUserItemVote( PublishedFileId_t nPublishedFileID, bool bVoteUp ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy011::GetUserItemVote( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy011::AddItemToFavorites( AppId_t nAppId, PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy011::RemoveItemFromFavorites( AppId_t nAppId, PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy011::SubscribeItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy011::UnsubscribeItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
uint32 Steam_UGC_Legacy011::GetNumSubscribedItems() { return 0; }
uint32 Steam_UGC_Legacy011::GetSubscribedItems( PublishedFileId_t* pvecPublishedFileID, uint32 cMaxEntries ) { return 0; }
uint32 Steam_UGC_Legacy011::GetItemState( PublishedFileId_t nPublishedFileID ) { return 0; }
bool Steam_UGC_Legacy011::GetItemInstallInfo( PublishedFileId_t nPublishedFileID, uint64 *punSizeOnDisk, char *pchFolder, uint32 cchFolderSize, uint32 *punTimeStamp ) { return false; }
bool Steam_UGC_Legacy011::GetItemDownloadInfo( PublishedFileId_t nPublishedFileID, uint64 *punBytesDownloaded, uint64 *punBytesTotal ) { return false; }
bool Steam_UGC_Legacy011::DownloadItem( PublishedFileId_t nPublishedFileID, bool bHighPriority ) { return false; }
bool Steam_UGC_Legacy011::BInitWorkshopForGameServer( DepotId_t unWorkshopDepotID, const char *pszFolder ) { return false; }
void Steam_UGC_Legacy011::SuspendDownloads( bool bSuspend ) {  }
SteamAPICall_t Steam_UGC_Legacy011::StartPlaytimeTracking( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy011::StopPlaytimeTracking( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy011::StopPlaytimeTrackingForAllItems() { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy011::AddDependency( PublishedFileId_t nParentPublishedFileID, PublishedFileId_t nChildPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy011::RemoveDependency( PublishedFileId_t nParentPublishedFileID, PublishedFileId_t nChildPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy011::AddAppDependency( PublishedFileId_t nPublishedFileID, AppId_t nAppID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy011::RemoveAppDependency( PublishedFileId_t nPublishedFileID, AppId_t nAppID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy011::GetAppDependencies( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy011::DeleteItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }

UGCQueryHandle_t Steam_UGC_Legacy018::CreateQueryUserUGCRequest( AccountID_t unAccountID, EUserUGCList eListType, EUGCMatchingUGCType eMatchingUGCType, EUserUGCListSortOrder eSortOrder, AppId_t nCreatorAppID, AppId_t nConsumerAppID, uint32 unPage ) { return 0; }
UGCQueryHandle_t Steam_UGC_Legacy018::CreateQueryAllUGCRequestCursor( EUGCQuery eQueryType, EUGCMatchingUGCType eMatchingeMatchingUGCTypeFileType, AppId_t nCreatorAppID, AppId_t nConsumerAppID, const char *pchCursor ) { return 0; }
UGCQueryHandle_t Steam_UGC_Legacy018::CreateQueryAllUGCRequestPage( EUGCQuery eQueryType, EUGCMatchingUGCType eMatchingeMatchingUGCTypeFileType, AppId_t nCreatorAppID, AppId_t nConsumerAppID, uint32 unPage ) { return 0; }
UGCQueryHandle_t Steam_UGC_Legacy018::CreateQueryUGCDetailsRequest( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return 0; }
SteamAPICall_t Steam_UGC_Legacy018::SendQueryUGCRequest( UGCQueryHandle_t handle ) { return k_uAPICallInvalid; }
bool Steam_UGC_Legacy018::GetQueryUGCResult( UGCQueryHandle_t handle, uint32 index, SteamUGCDetails_t *pDetails ) { return false; }
uint32 Steam_UGC_Legacy018::GetQueryUGCNumTags( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy018::GetQueryUGCTag( UGCQueryHandle_t handle, uint32 index, uint32 indexTag, char* pchValue, uint32 cchValueSize ) { return false; }
bool Steam_UGC_Legacy018::GetQueryUGCTagDisplayName( UGCQueryHandle_t handle, uint32 index, uint32 indexTag, char* pchValue, uint32 cchValueSize ) { return false; }
bool Steam_UGC_Legacy018::GetQueryUGCPreviewURL( UGCQueryHandle_t handle, uint32 index, char *pchURL, uint32 cchURLSize ) { return false; }
bool Steam_UGC_Legacy018::GetQueryUGCMetadata( UGCQueryHandle_t handle, uint32 index, char *pchMetadata, uint32 cchMetadatasize ) { return false; }
bool Steam_UGC_Legacy018::GetQueryUGCChildren( UGCQueryHandle_t handle, uint32 index, PublishedFileId_t* pvecPublishedFileID, uint32 cMaxEntries ) { return false; }
bool Steam_UGC_Legacy018::GetQueryUGCStatistic( UGCQueryHandle_t handle, uint32 index, EItemStatistic eStatType, uint64 *pStatValue ) { return false; }
uint32 Steam_UGC_Legacy018::GetQueryUGCNumAdditionalPreviews( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy018::GetQueryUGCAdditionalPreview( UGCQueryHandle_t handle, uint32 index, uint32 previewIndex, char *pchURLOrVideoID, uint32 cchURLSize, char *pchOriginalFileName, uint32 cchOriginalFileNameSize, EItemPreviewType *pPreviewType ) { return false; }
uint32 Steam_UGC_Legacy018::GetQueryUGCNumKeyValueTags( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy018::GetQueryFirstUGCKeyValueTag( UGCQueryHandle_t handle, uint32 index, const char *pchKey, char *pchValue, uint32 cchValueSize ) { return false; }
bool Steam_UGC_Legacy018::GetQueryUGCKeyValueTag( UGCQueryHandle_t handle, uint32 index, uint32 keyValueTagIndex, char *pchKey, uint32 cchKeySize, char *pchValue, uint32 cchValueSize ) { return false; }
uint32 Steam_UGC_Legacy018::GetQueryUGCContentDescriptors( UGCQueryHandle_t handle, uint32 index, EUGCContentDescriptorID *pvecDescriptors, uint32 cMaxEntries ) { return 0; }
bool Steam_UGC_Legacy018::ReleaseQueryUGCRequest( UGCQueryHandle_t handle ) { return false; }
bool Steam_UGC_Legacy018::AddRequiredTag( UGCQueryHandle_t handle, const char *pTagName ) { return false; }
bool Steam_UGC_Legacy018::AddRequiredTagGroup( UGCQueryHandle_t handle, const SteamParamStringArray_t *pTagGroups ) { return false; }
bool Steam_UGC_Legacy018::AddExcludedTag( UGCQueryHandle_t handle, const char *pTagName ) { return false; }
bool Steam_UGC_Legacy018::SetReturnOnlyIDs( UGCQueryHandle_t handle, bool bReturnOnlyIDs ) { return false; }
bool Steam_UGC_Legacy018::SetReturnKeyValueTags( UGCQueryHandle_t handle, bool bReturnKeyValueTags ) { return false; }
bool Steam_UGC_Legacy018::SetReturnLongDescription( UGCQueryHandle_t handle, bool bReturnLongDescription ) { return false; }
bool Steam_UGC_Legacy018::SetReturnMetadata( UGCQueryHandle_t handle, bool bReturnMetadata ) { return false; }
bool Steam_UGC_Legacy018::SetReturnChildren( UGCQueryHandle_t handle, bool bReturnChildren ) { return false; }
bool Steam_UGC_Legacy018::SetReturnAdditionalPreviews( UGCQueryHandle_t handle, bool bReturnAdditionalPreviews ) { return false; }
bool Steam_UGC_Legacy018::SetReturnTotalOnly( UGCQueryHandle_t handle, bool bReturnTotalOnly ) { return false; }
bool Steam_UGC_Legacy018::SetReturnPlaytimeStats( UGCQueryHandle_t handle, uint32 unDays ) { return false; }
bool Steam_UGC_Legacy018::SetLanguage( UGCQueryHandle_t handle, const char *pchLanguage ) { return false; }
bool Steam_UGC_Legacy018::SetAllowCachedResponse( UGCQueryHandle_t handle, uint32 unMaxAgeSeconds ) { return false; }
bool Steam_UGC_Legacy018::SetCloudFileNameFilter( UGCQueryHandle_t handle, const char *pMatchCloudFileName ) { return false; }
bool Steam_UGC_Legacy018::SetMatchAnyTag( UGCQueryHandle_t handle, bool bMatchAnyTag ) { return false; }
bool Steam_UGC_Legacy018::SetSearchText( UGCQueryHandle_t handle, const char *pSearchText ) { return false; }
bool Steam_UGC_Legacy018::SetRankedByTrendDays( UGCQueryHandle_t handle, uint32 unDays ) { return false; }
bool Steam_UGC_Legacy018::SetTimeCreatedDateRange( UGCQueryHandle_t handle, RTime32 rtStart, RTime32 rtEnd ) { return false; }
bool Steam_UGC_Legacy018::SetTimeUpdatedDateRange( UGCQueryHandle_t handle, RTime32 rtStart, RTime32 rtEnd ) { return false; }
bool Steam_UGC_Legacy018::AddRequiredKeyValueTag( UGCQueryHandle_t handle, const char *pKey, const char *pValue ) { return false; }
SteamAPICall_t Steam_UGC_Legacy018::RequestUGCDetails( PublishedFileId_t nPublishedFileID, uint32 unMaxAgeSeconds ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy018::CreateItem( AppId_t nConsumerAppId, EWorkshopFileType eFileType ) { return k_uAPICallInvalid; }
UGCUpdateHandle_t Steam_UGC_Legacy018::StartItemUpdate( AppId_t nConsumerAppId, PublishedFileId_t nPublishedFileID ) { return 0; }
bool Steam_UGC_Legacy018::SetItemTitle( UGCUpdateHandle_t handle, const char *pchTitle ) { return false; }
bool Steam_UGC_Legacy018::SetItemDescription( UGCUpdateHandle_t handle, const char *pchDescription ) { return false; }
bool Steam_UGC_Legacy018::SetItemUpdateLanguage( UGCUpdateHandle_t handle, const char *pchLanguage ) { return false; }
bool Steam_UGC_Legacy018::SetItemMetadata( UGCUpdateHandle_t handle, const char *pchMetaData ) { return false; }
bool Steam_UGC_Legacy018::SetItemVisibility( UGCUpdateHandle_t handle, ERemoteStoragePublishedFileVisibility eVisibility ) { return false; }
bool Steam_UGC_Legacy018::SetItemTags( UGCUpdateHandle_t updateHandle, const SteamParamStringArray_t *pTags, bool bAllowAdminTags ) { return false; }
bool Steam_UGC_Legacy018::SetItemContent( UGCUpdateHandle_t handle, const char *pszContentFolder ) { return false; }
bool Steam_UGC_Legacy018::SetItemPreview( UGCUpdateHandle_t handle, const char *pszPreviewFile ) { return false; }
bool Steam_UGC_Legacy018::SetAllowLegacyUpload( UGCUpdateHandle_t handle, bool bAllowLegacyUpload ) { return false; }
bool Steam_UGC_Legacy018::RemoveAllItemKeyValueTags( UGCUpdateHandle_t handle ) { return false; }
bool Steam_UGC_Legacy018::RemoveItemKeyValueTags( UGCUpdateHandle_t handle, const char *pchKey ) { return false; }
bool Steam_UGC_Legacy018::AddItemKeyValueTag( UGCUpdateHandle_t handle, const char *pchKey, const char *pchValue ) { return false; }
bool Steam_UGC_Legacy018::AddItemPreviewFile( UGCUpdateHandle_t handle, const char *pszPreviewFile, EItemPreviewType type ) { return false; }
bool Steam_UGC_Legacy018::AddItemPreviewVideo( UGCUpdateHandle_t handle, const char *pszVideoID ) { return false; }
bool Steam_UGC_Legacy018::UpdateItemPreviewFile( UGCUpdateHandle_t handle, uint32 index, const char *pszPreviewFile ) { return false; }
bool Steam_UGC_Legacy018::UpdateItemPreviewVideo( UGCUpdateHandle_t handle, uint32 index, const char *pszVideoID ) { return false; }
bool Steam_UGC_Legacy018::RemoveItemPreview( UGCUpdateHandle_t handle, uint32 index ) { return false; }
bool Steam_UGC_Legacy018::AddContentDescriptor( UGCUpdateHandle_t handle, EUGCContentDescriptorID descid ) { return false; }
bool Steam_UGC_Legacy018::RemoveContentDescriptor( UGCUpdateHandle_t handle, EUGCContentDescriptorID descid ) { return false; }
SteamAPICall_t Steam_UGC_Legacy018::SubmitItemUpdate( UGCUpdateHandle_t handle, const char *pchChangeNote ) { return k_uAPICallInvalid; }
EItemUpdateStatus Steam_UGC_Legacy018::GetItemUpdateProgress( UGCUpdateHandle_t handle, uint64 *punBytesProcessed, uint64* punBytesTotal ) { return (EItemUpdateStatus)0; }
SteamAPICall_t Steam_UGC_Legacy018::SetUserItemVote( PublishedFileId_t nPublishedFileID, bool bVoteUp ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy018::GetUserItemVote( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy018::AddItemToFavorites( AppId_t nAppId, PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy018::RemoveItemFromFavorites( AppId_t nAppId, PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy018::SubscribeItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy018::UnsubscribeItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
uint32 Steam_UGC_Legacy018::GetNumSubscribedItems() { return 0; }
uint32 Steam_UGC_Legacy018::GetSubscribedItems( PublishedFileId_t* pvecPublishedFileID, uint32 cMaxEntries ) { return 0; }
uint32 Steam_UGC_Legacy018::GetItemState( PublishedFileId_t nPublishedFileID ) { return 0; }
bool Steam_UGC_Legacy018::GetItemInstallInfo( PublishedFileId_t nPublishedFileID, uint64 *punSizeOnDisk, char *pchFolder, uint32 cchFolderSize, uint32 *punTimeStamp ) { return false; }
bool Steam_UGC_Legacy018::GetItemDownloadInfo( PublishedFileId_t nPublishedFileID, uint64 *punBytesDownloaded, uint64 *punBytesTotal ) { return false; }
bool Steam_UGC_Legacy018::DownloadItem( PublishedFileId_t nPublishedFileID, bool bHighPriority ) { return false; }
bool Steam_UGC_Legacy018::BInitWorkshopForGameServer( DepotId_t unWorkshopDepotID, const char *pszFolder ) { return false; }
void Steam_UGC_Legacy018::SuspendDownloads( bool bSuspend ) {  }
SteamAPICall_t Steam_UGC_Legacy018::StartPlaytimeTracking( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy018::StopPlaytimeTracking( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy018::StopPlaytimeTrackingForAllItems() { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy018::AddDependency( PublishedFileId_t nParentPublishedFileID, PublishedFileId_t nChildPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy018::RemoveDependency( PublishedFileId_t nParentPublishedFileID, PublishedFileId_t nChildPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy018::AddAppDependency( PublishedFileId_t nPublishedFileID, AppId_t nAppID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy018::RemoveAppDependency( PublishedFileId_t nPublishedFileID, AppId_t nAppID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy018::GetAppDependencies( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy018::DeleteItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
bool Steam_UGC_Legacy018::ShowWorkshopEULA() { return false; }
SteamAPICall_t Steam_UGC_Legacy018::GetWorkshopEULAStatus() { return k_uAPICallInvalid; }
uint32 Steam_UGC_Legacy018::GetUserContentDescriptorPreferences( EUGCContentDescriptorID *pvecDescriptors, uint32 cMaxEntries ) { return 0; }

UGCQueryHandle_t Steam_UGC_Legacy019::CreateQueryUserUGCRequest( AccountID_t unAccountID, EUserUGCList eListType, EUGCMatchingUGCType eMatchingUGCType, EUserUGCListSortOrder eSortOrder, AppId_t nCreatorAppID, AppId_t nConsumerAppID, uint32 unPage ) { return 0; }
UGCQueryHandle_t Steam_UGC_Legacy019::CreateQueryAllUGCRequestCursor( EUGCQuery eQueryType, EUGCMatchingUGCType eMatchingeMatchingUGCTypeFileType, AppId_t nCreatorAppID, AppId_t nConsumerAppID, const char *pchCursor ) { return 0; }
UGCQueryHandle_t Steam_UGC_Legacy019::CreateQueryAllUGCRequestPage( EUGCQuery eQueryType, EUGCMatchingUGCType eMatchingeMatchingUGCTypeFileType, AppId_t nCreatorAppID, AppId_t nConsumerAppID, uint32 unPage ) { return 0; }
UGCQueryHandle_t Steam_UGC_Legacy019::CreateQueryUGCDetailsRequest( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return 0; }
SteamAPICall_t Steam_UGC_Legacy019::SendQueryUGCRequest( UGCQueryHandle_t handle ) { return k_uAPICallInvalid; }
bool Steam_UGC_Legacy019::GetQueryUGCResult( UGCQueryHandle_t handle, uint32 index, SteamUGCDetails_t *pDetails ) { return false; }
uint32 Steam_UGC_Legacy019::GetQueryUGCNumTags( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy019::GetQueryUGCTag( UGCQueryHandle_t handle, uint32 index, uint32 indexTag, char* pchValue, uint32 cchValueSize ) { return false; }
bool Steam_UGC_Legacy019::GetQueryUGCTagDisplayName( UGCQueryHandle_t handle, uint32 index, uint32 indexTag, char* pchValue, uint32 cchValueSize ) { return false; }
bool Steam_UGC_Legacy019::GetQueryUGCPreviewURL( UGCQueryHandle_t handle, uint32 index, char *pchURL, uint32 cchURLSize ) { return false; }
bool Steam_UGC_Legacy019::GetQueryUGCMetadata( UGCQueryHandle_t handle, uint32 index, char *pchMetadata, uint32 cchMetadatasize ) { return false; }
bool Steam_UGC_Legacy019::GetQueryUGCChildren( UGCQueryHandle_t handle, uint32 index, PublishedFileId_t* pvecPublishedFileID, uint32 cMaxEntries ) { return false; }
bool Steam_UGC_Legacy019::GetQueryUGCStatistic( UGCQueryHandle_t handle, uint32 index, EItemStatistic eStatType, uint64 *pStatValue ) { return false; }
uint32 Steam_UGC_Legacy019::GetQueryUGCNumAdditionalPreviews( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy019::GetQueryUGCAdditionalPreview( UGCQueryHandle_t handle, uint32 index, uint32 previewIndex, char *pchURLOrVideoID, uint32 cchURLSize, char *pchOriginalFileName, uint32 cchOriginalFileNameSize, EItemPreviewType *pPreviewType ) { return false; }
uint32 Steam_UGC_Legacy019::GetQueryUGCNumKeyValueTags( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy019::GetQueryFirstUGCKeyValueTag( UGCQueryHandle_t handle, uint32 index, const char *pchKey, char *pchValue, uint32 cchValueSize ) { return false; }
bool Steam_UGC_Legacy019::GetQueryUGCKeyValueTag( UGCQueryHandle_t handle, uint32 index, uint32 keyValueTagIndex, char *pchKey, uint32 cchKeySize, char *pchValue, uint32 cchValueSize ) { return false; }
uint32 Steam_UGC_Legacy019::GetQueryUGCContentDescriptors( UGCQueryHandle_t handle, uint32 index, EUGCContentDescriptorID *pvecDescriptors, uint32 cMaxEntries ) { return 0; }
bool Steam_UGC_Legacy019::ReleaseQueryUGCRequest( UGCQueryHandle_t handle ) { return false; }
bool Steam_UGC_Legacy019::AddRequiredTag( UGCQueryHandle_t handle, const char *pTagName ) { return false; }
bool Steam_UGC_Legacy019::AddRequiredTagGroup( UGCQueryHandle_t handle, const SteamParamStringArray_t *pTagGroups ) { return false; }
bool Steam_UGC_Legacy019::AddExcludedTag( UGCQueryHandle_t handle, const char *pTagName ) { return false; }
bool Steam_UGC_Legacy019::SetReturnOnlyIDs( UGCQueryHandle_t handle, bool bReturnOnlyIDs ) { return false; }
bool Steam_UGC_Legacy019::SetReturnKeyValueTags( UGCQueryHandle_t handle, bool bReturnKeyValueTags ) { return false; }
bool Steam_UGC_Legacy019::SetReturnLongDescription( UGCQueryHandle_t handle, bool bReturnLongDescription ) { return false; }
bool Steam_UGC_Legacy019::SetReturnMetadata( UGCQueryHandle_t handle, bool bReturnMetadata ) { return false; }
bool Steam_UGC_Legacy019::SetReturnChildren( UGCQueryHandle_t handle, bool bReturnChildren ) { return false; }
bool Steam_UGC_Legacy019::SetReturnAdditionalPreviews( UGCQueryHandle_t handle, bool bReturnAdditionalPreviews ) { return false; }
bool Steam_UGC_Legacy019::SetReturnTotalOnly( UGCQueryHandle_t handle, bool bReturnTotalOnly ) { return false; }
bool Steam_UGC_Legacy019::SetReturnPlaytimeStats( UGCQueryHandle_t handle, uint32 unDays ) { return false; }
bool Steam_UGC_Legacy019::SetLanguage( UGCQueryHandle_t handle, const char *pchLanguage ) { return false; }
bool Steam_UGC_Legacy019::SetAllowCachedResponse( UGCQueryHandle_t handle, uint32 unMaxAgeSeconds ) { return false; }
bool Steam_UGC_Legacy019::SetAdminQuery( UGCUpdateHandle_t handle, bool bAdminQuery ) { return false; }
bool Steam_UGC_Legacy019::SetCloudFileNameFilter( UGCQueryHandle_t handle, const char *pMatchCloudFileName ) { return false; }
bool Steam_UGC_Legacy019::SetMatchAnyTag( UGCQueryHandle_t handle, bool bMatchAnyTag ) { return false; }
bool Steam_UGC_Legacy019::SetSearchText( UGCQueryHandle_t handle, const char *pSearchText ) { return false; }
bool Steam_UGC_Legacy019::SetRankedByTrendDays( UGCQueryHandle_t handle, uint32 unDays ) { return false; }
bool Steam_UGC_Legacy019::SetTimeCreatedDateRange( UGCQueryHandle_t handle, RTime32 rtStart, RTime32 rtEnd ) { return false; }
bool Steam_UGC_Legacy019::SetTimeUpdatedDateRange( UGCQueryHandle_t handle, RTime32 rtStart, RTime32 rtEnd ) { return false; }
bool Steam_UGC_Legacy019::AddRequiredKeyValueTag( UGCQueryHandle_t handle, const char *pKey, const char *pValue ) { return false; }
SteamAPICall_t Steam_UGC_Legacy019::RequestUGCDetails_old( PublishedFileId_t nPublishedFileID, uint32 unMaxAgeSeconds ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy019::CreateItem( AppId_t nConsumerAppId, EWorkshopFileType eFileType ) { return k_uAPICallInvalid; }
UGCUpdateHandle_t Steam_UGC_Legacy019::StartItemUpdate( AppId_t nConsumerAppId, PublishedFileId_t nPublishedFileID ) { return 0; }
bool Steam_UGC_Legacy019::SetItemTitle( UGCUpdateHandle_t handle, const char *pchTitle ) { return false; }
bool Steam_UGC_Legacy019::SetItemDescription( UGCUpdateHandle_t handle, const char *pchDescription ) { return false; }
bool Steam_UGC_Legacy019::SetItemUpdateLanguage( UGCUpdateHandle_t handle, const char *pchLanguage ) { return false; }
bool Steam_UGC_Legacy019::SetItemMetadata( UGCUpdateHandle_t handle, const char *pchMetaData ) { return false; }
bool Steam_UGC_Legacy019::SetItemVisibility( UGCUpdateHandle_t handle, ERemoteStoragePublishedFileVisibility eVisibility ) { return false; }
bool Steam_UGC_Legacy019::SetItemTags( UGCUpdateHandle_t updateHandle, const SteamParamStringArray_t *pTags, bool bAllowAdminTags ) { return false; }
bool Steam_UGC_Legacy019::SetItemContent( UGCUpdateHandle_t handle, const char *pszContentFolder ) { return false; }
bool Steam_UGC_Legacy019::SetItemPreview( UGCUpdateHandle_t handle, const char *pszPreviewFile ) { return false; }
bool Steam_UGC_Legacy019::SetAllowLegacyUpload( UGCUpdateHandle_t handle, bool bAllowLegacyUpload ) { return false; }
bool Steam_UGC_Legacy019::RemoveAllItemKeyValueTags( UGCUpdateHandle_t handle ) { return false; }
bool Steam_UGC_Legacy019::RemoveItemKeyValueTags( UGCUpdateHandle_t handle, const char *pchKey ) { return false; }
bool Steam_UGC_Legacy019::AddItemKeyValueTag( UGCUpdateHandle_t handle, const char *pchKey, const char *pchValue ) { return false; }
bool Steam_UGC_Legacy019::AddItemPreviewFile( UGCUpdateHandle_t handle, const char *pszPreviewFile, EItemPreviewType type ) { return false; }
bool Steam_UGC_Legacy019::AddItemPreviewVideo( UGCUpdateHandle_t handle, const char *pszVideoID ) { return false; }
bool Steam_UGC_Legacy019::UpdateItemPreviewFile( UGCUpdateHandle_t handle, uint32 index, const char *pszPreviewFile ) { return false; }
bool Steam_UGC_Legacy019::UpdateItemPreviewVideo( UGCUpdateHandle_t handle, uint32 index, const char *pszVideoID ) { return false; }
bool Steam_UGC_Legacy019::RemoveItemPreview( UGCUpdateHandle_t handle, uint32 index ) { return false; }
bool Steam_UGC_Legacy019::AddContentDescriptor( UGCUpdateHandle_t handle, EUGCContentDescriptorID descid ) { return false; }
bool Steam_UGC_Legacy019::RemoveContentDescriptor( UGCUpdateHandle_t handle, EUGCContentDescriptorID descid ) { return false; }
SteamAPICall_t Steam_UGC_Legacy019::SubmitItemUpdate( UGCUpdateHandle_t handle, const char *pchChangeNote ) { return k_uAPICallInvalid; }
EItemUpdateStatus Steam_UGC_Legacy019::GetItemUpdateProgress( UGCUpdateHandle_t handle, uint64 *punBytesProcessed, uint64* punBytesTotal ) { return (EItemUpdateStatus)0; }
SteamAPICall_t Steam_UGC_Legacy019::SetUserItemVote( PublishedFileId_t nPublishedFileID, bool bVoteUp ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy019::GetUserItemVote( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy019::AddItemToFavorites( AppId_t nAppId, PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy019::RemoveItemFromFavorites( AppId_t nAppId, PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy019::SubscribeItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy019::UnsubscribeItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
uint32 Steam_UGC_Legacy019::GetNumSubscribedItems() { return 0; }
uint32 Steam_UGC_Legacy019::GetSubscribedItems( PublishedFileId_t* pvecPublishedFileID, uint32 cMaxEntries ) { return 0; }
uint32 Steam_UGC_Legacy019::GetItemState( PublishedFileId_t nPublishedFileID ) { return 0; }
bool Steam_UGC_Legacy019::GetItemInstallInfo( PublishedFileId_t nPublishedFileID, uint64 *punSizeOnDisk, char *pchFolder, uint32 cchFolderSize, uint32 *punTimeStamp ) { return false; }
bool Steam_UGC_Legacy019::GetItemDownloadInfo( PublishedFileId_t nPublishedFileID, uint64 *punBytesDownloaded, uint64 *punBytesTotal ) { return false; }
bool Steam_UGC_Legacy019::DownloadItem( PublishedFileId_t nPublishedFileID, bool bHighPriority ) { return false; }
bool Steam_UGC_Legacy019::BInitWorkshopForGameServer( DepotId_t unWorkshopDepotID, const char *pszFolder ) { return false; }
void Steam_UGC_Legacy019::SuspendDownloads( bool bSuspend ) {  }
SteamAPICall_t Steam_UGC_Legacy019::StartPlaytimeTracking( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy019::StopPlaytimeTracking( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy019::StopPlaytimeTrackingForAllItems() { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy019::AddDependency( PublishedFileId_t nParentPublishedFileID, PublishedFileId_t nChildPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy019::RemoveDependency( PublishedFileId_t nParentPublishedFileID, PublishedFileId_t nChildPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy019::AddAppDependency( PublishedFileId_t nPublishedFileID, AppId_t nAppID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy019::RemoveAppDependency( PublishedFileId_t nPublishedFileID, AppId_t nAppID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy019::GetAppDependencies( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy019::DeleteItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
bool Steam_UGC_Legacy019::ShowWorkshopEULA() { return false; }
SteamAPICall_t Steam_UGC_Legacy019::GetWorkshopEULAStatus() { return k_uAPICallInvalid; }
uint32 Steam_UGC_Legacy019::GetUserContentDescriptorPreferences( EUGCContentDescriptorID *pvecDescriptors, uint32 cMaxEntries ) { return 0; }

UGCQueryHandle_t Steam_UGC_Legacy020::CreateQueryUserUGCRequest( AccountID_t unAccountID, EUserUGCList eListType, EUGCMatchingUGCType eMatchingUGCType, EUserUGCListSortOrder eSortOrder, AppId_t nCreatorAppID, AppId_t nConsumerAppID, uint32 unPage ) { return 0; }
UGCQueryHandle_t Steam_UGC_Legacy020::CreateQueryAllUGCRequestCursor( EUGCQuery eQueryType, EUGCMatchingUGCType eMatchingeMatchingUGCTypeFileType, AppId_t nCreatorAppID, AppId_t nConsumerAppID, const char *pchCursor ) { return 0; }
UGCQueryHandle_t Steam_UGC_Legacy020::CreateQueryAllUGCRequestPage( EUGCQuery eQueryType, EUGCMatchingUGCType eMatchingeMatchingUGCTypeFileType, AppId_t nCreatorAppID, AppId_t nConsumerAppID, uint32 unPage ) { return 0; }
UGCQueryHandle_t Steam_UGC_Legacy020::CreateQueryUGCDetailsRequest( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return 0; }
SteamAPICall_t Steam_UGC_Legacy020::SendQueryUGCRequest( UGCQueryHandle_t handle ) { return k_uAPICallInvalid; }
bool Steam_UGC_Legacy020::GetQueryUGCResult( UGCQueryHandle_t handle, uint32 index, SteamUGCDetails_t *pDetails ) { return false; }
uint32 Steam_UGC_Legacy020::GetQueryUGCNumTags( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy020::GetQueryUGCTag( UGCQueryHandle_t handle, uint32 index, uint32 indexTag, char* pchValue, uint32 cchValueSize ) { return false; }
bool Steam_UGC_Legacy020::GetQueryUGCTagDisplayName( UGCQueryHandle_t handle, uint32 index, uint32 indexTag, char* pchValue, uint32 cchValueSize ) { return false; }
bool Steam_UGC_Legacy020::GetQueryUGCPreviewURL( UGCQueryHandle_t handle, uint32 index, char *pchURL, uint32 cchURLSize ) { return false; }
bool Steam_UGC_Legacy020::GetQueryUGCMetadata( UGCQueryHandle_t handle, uint32 index, char *pchMetadata, uint32 cchMetadatasize ) { return false; }
bool Steam_UGC_Legacy020::GetQueryUGCChildren( UGCQueryHandle_t handle, uint32 index, PublishedFileId_t* pvecPublishedFileID, uint32 cMaxEntries ) { return false; }
bool Steam_UGC_Legacy020::GetQueryUGCStatistic( UGCQueryHandle_t handle, uint32 index, EItemStatistic eStatType, uint64 *pStatValue ) { return false; }
uint32 Steam_UGC_Legacy020::GetQueryUGCNumAdditionalPreviews( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy020::GetQueryUGCAdditionalPreview( UGCQueryHandle_t handle, uint32 index, uint32 previewIndex, char *pchURLOrVideoID, uint32 cchURLSize, char *pchOriginalFileName, uint32 cchOriginalFileNameSize, EItemPreviewType *pPreviewType ) { return false; }
uint32 Steam_UGC_Legacy020::GetQueryUGCNumKeyValueTags( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy020::GetQueryFirstUGCKeyValueTag( UGCQueryHandle_t handle, uint32 index, const char *pchKey, char *pchValue, uint32 cchValueSize ) { return false; }
bool Steam_UGC_Legacy020::GetQueryUGCKeyValueTag( UGCQueryHandle_t handle, uint32 index, uint32 keyValueTagIndex, char *pchKey, uint32 cchKeySize, char *pchValue, uint32 cchValueSize ) { return false; }
uint32 Steam_UGC_Legacy020::GetNumSupportedGameVersions( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy020::GetSupportedGameVersionData( UGCQueryHandle_t handle, uint32 index, uint32 versionIndex, char *pchGameBranchMin, char *pchGameBranchMax, uint32 cchGameBranchSize ) { return false; }
uint32 Steam_UGC_Legacy020::GetQueryUGCContentDescriptors( UGCQueryHandle_t handle, uint32 index, EUGCContentDescriptorID *pvecDescriptors, uint32 cMaxEntries ) { return 0; }
bool Steam_UGC_Legacy020::ReleaseQueryUGCRequest( UGCQueryHandle_t handle ) { return false; }
bool Steam_UGC_Legacy020::AddRequiredTag( UGCQueryHandle_t handle, const char *pTagName ) { return false; }
bool Steam_UGC_Legacy020::AddRequiredTagGroup( UGCQueryHandle_t handle, const SteamParamStringArray_t *pTagGroups ) { return false; }
bool Steam_UGC_Legacy020::AddExcludedTag( UGCQueryHandle_t handle, const char *pTagName ) { return false; }
bool Steam_UGC_Legacy020::SetReturnOnlyIDs( UGCQueryHandle_t handle, bool bReturnOnlyIDs ) { return false; }
bool Steam_UGC_Legacy020::SetReturnKeyValueTags( UGCQueryHandle_t handle, bool bReturnKeyValueTags ) { return false; }
bool Steam_UGC_Legacy020::SetReturnLongDescription( UGCQueryHandle_t handle, bool bReturnLongDescription ) { return false; }
bool Steam_UGC_Legacy020::SetReturnMetadata( UGCQueryHandle_t handle, bool bReturnMetadata ) { return false; }
bool Steam_UGC_Legacy020::SetReturnChildren( UGCQueryHandle_t handle, bool bReturnChildren ) { return false; }
bool Steam_UGC_Legacy020::SetReturnAdditionalPreviews( UGCQueryHandle_t handle, bool bReturnAdditionalPreviews ) { return false; }
bool Steam_UGC_Legacy020::SetReturnTotalOnly( UGCQueryHandle_t handle, bool bReturnTotalOnly ) { return false; }
bool Steam_UGC_Legacy020::SetReturnPlaytimeStats( UGCQueryHandle_t handle, uint32 unDays ) { return false; }
bool Steam_UGC_Legacy020::SetLanguage( UGCQueryHandle_t handle, const char *pchLanguage ) { return false; }
bool Steam_UGC_Legacy020::SetAllowCachedResponse( UGCQueryHandle_t handle, uint32 unMaxAgeSeconds ) { return false; }
bool Steam_UGC_Legacy020::SetAdminQuery( UGCUpdateHandle_t handle, bool bAdminQuery ) { return false; }
bool Steam_UGC_Legacy020::SetCloudFileNameFilter( UGCQueryHandle_t handle, const char *pMatchCloudFileName ) { return false; }
bool Steam_UGC_Legacy020::SetMatchAnyTag( UGCQueryHandle_t handle, bool bMatchAnyTag ) { return false; }
bool Steam_UGC_Legacy020::SetSearchText( UGCQueryHandle_t handle, const char *pSearchText ) { return false; }
bool Steam_UGC_Legacy020::SetRankedByTrendDays( UGCQueryHandle_t handle, uint32 unDays ) { return false; }
bool Steam_UGC_Legacy020::SetTimeCreatedDateRange( UGCQueryHandle_t handle, RTime32 rtStart, RTime32 rtEnd ) { return false; }
bool Steam_UGC_Legacy020::SetTimeUpdatedDateRange( UGCQueryHandle_t handle, RTime32 rtStart, RTime32 rtEnd ) { return false; }
bool Steam_UGC_Legacy020::AddRequiredKeyValueTag( UGCQueryHandle_t handle, const char *pKey, const char *pValue ) { return false; }
SteamAPICall_t Steam_UGC_Legacy020::RequestUGCDetails( PublishedFileId_t nPublishedFileID, uint32 unMaxAgeSeconds ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy020::CreateItem( AppId_t nConsumerAppId, EWorkshopFileType eFileType ) { return k_uAPICallInvalid; }
UGCUpdateHandle_t Steam_UGC_Legacy020::StartItemUpdate( AppId_t nConsumerAppId, PublishedFileId_t nPublishedFileID ) { return 0; }
bool Steam_UGC_Legacy020::SetItemTitle( UGCUpdateHandle_t handle, const char *pchTitle ) { return false; }
bool Steam_UGC_Legacy020::SetItemDescription( UGCUpdateHandle_t handle, const char *pchDescription ) { return false; }
bool Steam_UGC_Legacy020::SetItemUpdateLanguage( UGCUpdateHandle_t handle, const char *pchLanguage ) { return false; }
bool Steam_UGC_Legacy020::SetItemMetadata( UGCUpdateHandle_t handle, const char *pchMetaData ) { return false; }
bool Steam_UGC_Legacy020::SetItemVisibility( UGCUpdateHandle_t handle, ERemoteStoragePublishedFileVisibility eVisibility ) { return false; }
bool Steam_UGC_Legacy020::SetItemTags( UGCUpdateHandle_t updateHandle, const SteamParamStringArray_t *pTags, bool bAllowAdminTags ) { return false; }
bool Steam_UGC_Legacy020::SetItemContent( UGCUpdateHandle_t handle, const char *pszContentFolder ) { return false; }
bool Steam_UGC_Legacy020::SetItemPreview( UGCUpdateHandle_t handle, const char *pszPreviewFile ) { return false; }
bool Steam_UGC_Legacy020::SetAllowLegacyUpload( UGCUpdateHandle_t handle, bool bAllowLegacyUpload ) { return false; }
bool Steam_UGC_Legacy020::RemoveAllItemKeyValueTags( UGCUpdateHandle_t handle ) { return false; }
bool Steam_UGC_Legacy020::RemoveItemKeyValueTags( UGCUpdateHandle_t handle, const char *pchKey ) { return false; }
bool Steam_UGC_Legacy020::AddItemKeyValueTag( UGCUpdateHandle_t handle, const char *pchKey, const char *pchValue ) { return false; }
bool Steam_UGC_Legacy020::AddItemPreviewFile( UGCUpdateHandle_t handle, const char *pszPreviewFile, EItemPreviewType type ) { return false; }
bool Steam_UGC_Legacy020::AddItemPreviewVideo( UGCUpdateHandle_t handle, const char *pszVideoID ) { return false; }
bool Steam_UGC_Legacy020::UpdateItemPreviewFile( UGCUpdateHandle_t handle, uint32 index, const char *pszPreviewFile ) { return false; }
bool Steam_UGC_Legacy020::UpdateItemPreviewVideo( UGCUpdateHandle_t handle, uint32 index, const char *pszVideoID ) { return false; }
bool Steam_UGC_Legacy020::RemoveItemPreview( UGCUpdateHandle_t handle, uint32 index ) { return false; }
bool Steam_UGC_Legacy020::AddContentDescriptor( UGCUpdateHandle_t handle, EUGCContentDescriptorID descid ) { return false; }
bool Steam_UGC_Legacy020::RemoveContentDescriptor( UGCUpdateHandle_t handle, EUGCContentDescriptorID descid ) { return false; }
bool Steam_UGC_Legacy020::SetRequiredGameVersions( UGCUpdateHandle_t handle, const char *pszGameBranchMin, const char *pszGameBranchMax ) { return false; }
SteamAPICall_t Steam_UGC_Legacy020::SubmitItemUpdate( UGCUpdateHandle_t handle, const char *pchChangeNote ) { return k_uAPICallInvalid; }
EItemUpdateStatus Steam_UGC_Legacy020::GetItemUpdateProgress( UGCUpdateHandle_t handle, uint64 *punBytesProcessed, uint64* punBytesTotal ) { return (EItemUpdateStatus)0; }
SteamAPICall_t Steam_UGC_Legacy020::SetUserItemVote( PublishedFileId_t nPublishedFileID, bool bVoteUp ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy020::GetUserItemVote( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy020::AddItemToFavorites( AppId_t nAppId, PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy020::RemoveItemFromFavorites( AppId_t nAppId, PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy020::SubscribeItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy020::UnsubscribeItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
uint32 Steam_UGC_Legacy020::GetNumSubscribedItems() { return 0; }
uint32 Steam_UGC_Legacy020::GetSubscribedItems( PublishedFileId_t* pvecPublishedFileID, uint32 cMaxEntries ) { return 0; }
uint32 Steam_UGC_Legacy020::GetItemState( PublishedFileId_t nPublishedFileID ) { return 0; }
bool Steam_UGC_Legacy020::GetItemInstallInfo( PublishedFileId_t nPublishedFileID, uint64 *punSizeOnDisk, char *pchFolder, uint32 cchFolderSize, uint32 *punTimeStamp ) { return false; }
bool Steam_UGC_Legacy020::GetItemDownloadInfo( PublishedFileId_t nPublishedFileID, uint64 *punBytesDownloaded, uint64 *punBytesTotal ) { return false; }
bool Steam_UGC_Legacy020::DownloadItem( PublishedFileId_t nPublishedFileID, bool bHighPriority ) { return false; }
bool Steam_UGC_Legacy020::BInitWorkshopForGameServer( DepotId_t unWorkshopDepotID, const char *pszFolder ) { return false; }
void Steam_UGC_Legacy020::SuspendDownloads( bool bSuspend ) {  }
SteamAPICall_t Steam_UGC_Legacy020::StartPlaytimeTracking( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy020::StopPlaytimeTracking( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy020::StopPlaytimeTrackingForAllItems() { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy020::AddDependency( PublishedFileId_t nParentPublishedFileID, PublishedFileId_t nChildPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy020::RemoveDependency( PublishedFileId_t nParentPublishedFileID, PublishedFileId_t nChildPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy020::AddAppDependency( PublishedFileId_t nPublishedFileID, AppId_t nAppID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy020::RemoveAppDependency( PublishedFileId_t nPublishedFileID, AppId_t nAppID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy020::GetAppDependencies( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy020::DeleteItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
bool Steam_UGC_Legacy020::ShowWorkshopEULA() { return false; }
SteamAPICall_t Steam_UGC_Legacy020::GetWorkshopEULAStatus() { return k_uAPICallInvalid; }
uint32 Steam_UGC_Legacy020::GetUserContentDescriptorPreferences( EUGCContentDescriptorID *pvecDescriptors, uint32 cMaxEntries ) { return 0; }

UGCQueryHandle_t Steam_UGC_Legacy021::CreateQueryUserUGCRequest( AccountID_t unAccountID, EUserUGCList eListType, EUGCMatchingUGCType eMatchingUGCType, EUserUGCListSortOrder eSortOrder, AppId_t nCreatorAppID, AppId_t nConsumerAppID, uint32 unPage ) { return 0; }
UGCQueryHandle_t Steam_UGC_Legacy021::CreateQueryAllUGCRequestCursor( EUGCQuery eQueryType, EUGCMatchingUGCType eMatchingeMatchingUGCTypeFileType, AppId_t nCreatorAppID, AppId_t nConsumerAppID, const char *pchCursor ) { return 0; }
UGCQueryHandle_t Steam_UGC_Legacy021::CreateQueryAllUGCRequestPage( EUGCQuery eQueryType, EUGCMatchingUGCType eMatchingeMatchingUGCTypeFileType, AppId_t nCreatorAppID, AppId_t nConsumerAppID, uint32 unPage ) { return 0; }
UGCQueryHandle_t Steam_UGC_Legacy021::CreateQueryUGCDetailsRequest( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return 0; }
SteamAPICall_t Steam_UGC_Legacy021::SendQueryUGCRequest( UGCQueryHandle_t handle ) { return k_uAPICallInvalid; }
bool Steam_UGC_Legacy021::GetQueryUGCResult( UGCQueryHandle_t handle, uint32 index, SteamUGCDetails_t *pDetails ) { return false; }
uint32 Steam_UGC_Legacy021::GetQueryUGCNumTags( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy021::GetQueryUGCTag( UGCQueryHandle_t handle, uint32 index, uint32 indexTag, char* pchValue, uint32 cchValueSize ) { return false; }
bool Steam_UGC_Legacy021::GetQueryUGCTagDisplayName( UGCQueryHandle_t handle, uint32 index, uint32 indexTag, char* pchValue, uint32 cchValueSize ) { return false; }
bool Steam_UGC_Legacy021::GetQueryUGCPreviewURL( UGCQueryHandle_t handle, uint32 index, char *pchURL, uint32 cchURLSize ) { return false; }
bool Steam_UGC_Legacy021::GetQueryUGCMetadata( UGCQueryHandle_t handle, uint32 index, char *pchMetadata, uint32 cchMetadatasize ) { return false; }
bool Steam_UGC_Legacy021::GetQueryUGCChildren( UGCQueryHandle_t handle, uint32 index, PublishedFileId_t* pvecPublishedFileID, uint32 cMaxEntries ) { return false; }
bool Steam_UGC_Legacy021::GetQueryUGCStatistic( UGCQueryHandle_t handle, uint32 index, EItemStatistic eStatType, uint64 *pStatValue ) { return false; }
uint32 Steam_UGC_Legacy021::GetQueryUGCNumAdditionalPreviews( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy021::GetQueryUGCAdditionalPreview( UGCQueryHandle_t handle, uint32 index, uint32 previewIndex, char *pchURLOrVideoID, uint32 cchURLSize, char *pchOriginalFileName, uint32 cchOriginalFileNameSize, EItemPreviewType *pPreviewType ) { return false; }
uint32 Steam_UGC_Legacy021::GetQueryUGCNumKeyValueTags( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy021::GetQueryFirstUGCKeyValueTag( UGCQueryHandle_t handle, uint32 index, const char *pchKey, char *pchValue, uint32 cchValueSize ) { return false; }
bool Steam_UGC_Legacy021::GetQueryUGCKeyValueTag( UGCQueryHandle_t handle, uint32 index, uint32 keyValueTagIndex, char *pchKey, uint32 cchKeySize, char *pchValue, uint32 cchValueSize ) { return false; }
uint32 Steam_UGC_Legacy021::GetNumSupportedGameVersions( UGCQueryHandle_t handle, uint32 index ) { return 0; }
bool Steam_UGC_Legacy021::GetSupportedGameVersionData( UGCQueryHandle_t handle, uint32 index, uint32 versionIndex, char *pchGameBranchMin, char *pchGameBranchMax, uint32 cchGameBranchSize ) { return false; }
uint32 Steam_UGC_Legacy021::GetQueryUGCContentDescriptors( UGCQueryHandle_t handle, uint32 index, EUGCContentDescriptorID *pvecDescriptors, uint32 cMaxEntries ) { return 0; }
bool Steam_UGC_Legacy021::ReleaseQueryUGCRequest( UGCQueryHandle_t handle ) { return false; }
bool Steam_UGC_Legacy021::AddRequiredTag( UGCQueryHandle_t handle, const char *pTagName ) { return false; }
bool Steam_UGC_Legacy021::AddRequiredTagGroup( UGCQueryHandle_t handle, const SteamParamStringArray_t *pTagGroups ) { return false; }
bool Steam_UGC_Legacy021::AddExcludedTag( UGCQueryHandle_t handle, const char *pTagName ) { return false; }
bool Steam_UGC_Legacy021::SetReturnOnlyIDs( UGCQueryHandle_t handle, bool bReturnOnlyIDs ) { return false; }
bool Steam_UGC_Legacy021::SetReturnKeyValueTags( UGCQueryHandle_t handle, bool bReturnKeyValueTags ) { return false; }
bool Steam_UGC_Legacy021::SetReturnLongDescription( UGCQueryHandle_t handle, bool bReturnLongDescription ) { return false; }
bool Steam_UGC_Legacy021::SetReturnMetadata( UGCQueryHandle_t handle, bool bReturnMetadata ) { return false; }
bool Steam_UGC_Legacy021::SetReturnChildren( UGCQueryHandle_t handle, bool bReturnChildren ) { return false; }
bool Steam_UGC_Legacy021::SetReturnAdditionalPreviews( UGCQueryHandle_t handle, bool bReturnAdditionalPreviews ) { return false; }
bool Steam_UGC_Legacy021::SetReturnTotalOnly( UGCQueryHandle_t handle, bool bReturnTotalOnly ) { return false; }
bool Steam_UGC_Legacy021::SetReturnPlaytimeStats( UGCQueryHandle_t handle, uint32 unDays ) { return false; }
bool Steam_UGC_Legacy021::SetLanguage( UGCQueryHandle_t handle, const char *pchLanguage ) { return false; }
bool Steam_UGC_Legacy021::SetAllowCachedResponse( UGCQueryHandle_t handle, uint32 unMaxAgeSeconds ) { return false; }
bool Steam_UGC_Legacy021::SetAdminQuery( UGCUpdateHandle_t handle, bool bAdminQuery ) { return false; }
bool Steam_UGC_Legacy021::SetCloudFileNameFilter( UGCQueryHandle_t handle, const char *pMatchCloudFileName ) { return false; }
bool Steam_UGC_Legacy021::SetMatchAnyTag( UGCQueryHandle_t handle, bool bMatchAnyTag ) { return false; }
bool Steam_UGC_Legacy021::SetSearchText( UGCQueryHandle_t handle, const char *pSearchText ) { return false; }
bool Steam_UGC_Legacy021::SetRankedByTrendDays( UGCQueryHandle_t handle, uint32 unDays ) { return false; }
bool Steam_UGC_Legacy021::SetTimeCreatedDateRange( UGCQueryHandle_t handle, RTime32 rtStart, RTime32 rtEnd ) { return false; }
bool Steam_UGC_Legacy021::SetTimeUpdatedDateRange( UGCQueryHandle_t handle, RTime32 rtStart, RTime32 rtEnd ) { return false; }
bool Steam_UGC_Legacy021::AddRequiredKeyValueTag( UGCQueryHandle_t handle, const char *pKey, const char *pValue ) { return false; }
SteamAPICall_t Steam_UGC_Legacy021::RequestUGCDetails( PublishedFileId_t nPublishedFileID, uint32 unMaxAgeSeconds ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy021::CreateItem( AppId_t nConsumerAppId, EWorkshopFileType eFileType ) { return k_uAPICallInvalid; }
UGCUpdateHandle_t Steam_UGC_Legacy021::StartItemUpdate( AppId_t nConsumerAppId, PublishedFileId_t nPublishedFileID ) { return 0; }
bool Steam_UGC_Legacy021::SetItemTitle( UGCUpdateHandle_t handle, const char *pchTitle ) { return false; }
bool Steam_UGC_Legacy021::SetItemDescription( UGCUpdateHandle_t handle, const char *pchDescription ) { return false; }
bool Steam_UGC_Legacy021::SetItemUpdateLanguage( UGCUpdateHandle_t handle, const char *pchLanguage ) { return false; }
bool Steam_UGC_Legacy021::SetItemMetadata( UGCUpdateHandle_t handle, const char *pchMetaData ) { return false; }
bool Steam_UGC_Legacy021::SetItemVisibility( UGCUpdateHandle_t handle, ERemoteStoragePublishedFileVisibility eVisibility ) { return false; }
bool Steam_UGC_Legacy021::SetItemTags( UGCUpdateHandle_t updateHandle, const SteamParamStringArray_t *pTags, bool bAllowAdminTags ) { return false; }
bool Steam_UGC_Legacy021::SetItemContent( UGCUpdateHandle_t handle, const char *pszContentFolder ) { return false; }
bool Steam_UGC_Legacy021::SetItemPreview( UGCUpdateHandle_t handle, const char *pszPreviewFile ) { return false; }
bool Steam_UGC_Legacy021::SetAllowLegacyUpload( UGCUpdateHandle_t handle, bool bAllowLegacyUpload ) { return false; }
bool Steam_UGC_Legacy021::RemoveAllItemKeyValueTags( UGCUpdateHandle_t handle ) { return false; }
bool Steam_UGC_Legacy021::RemoveItemKeyValueTags( UGCUpdateHandle_t handle, const char *pchKey ) { return false; }
bool Steam_UGC_Legacy021::AddItemKeyValueTag( UGCUpdateHandle_t handle, const char *pchKey, const char *pchValue ) { return false; }
bool Steam_UGC_Legacy021::AddItemPreviewFile( UGCUpdateHandle_t handle, const char *pszPreviewFile, EItemPreviewType type ) { return false; }
bool Steam_UGC_Legacy021::AddItemPreviewVideo( UGCUpdateHandle_t handle, const char *pszVideoID ) { return false; }
bool Steam_UGC_Legacy021::UpdateItemPreviewFile( UGCUpdateHandle_t handle, uint32 index, const char *pszPreviewFile ) { return false; }
bool Steam_UGC_Legacy021::UpdateItemPreviewVideo( UGCUpdateHandle_t handle, uint32 index, const char *pszVideoID ) { return false; }
bool Steam_UGC_Legacy021::RemoveItemPreview( UGCUpdateHandle_t handle, uint32 index ) { return false; }
bool Steam_UGC_Legacy021::AddContentDescriptor( UGCUpdateHandle_t handle, EUGCContentDescriptorID descid ) { return false; }
bool Steam_UGC_Legacy021::RemoveContentDescriptor( UGCUpdateHandle_t handle, EUGCContentDescriptorID descid ) { return false; }
bool Steam_UGC_Legacy021::SetRequiredGameVersions( UGCUpdateHandle_t handle, const char *pszGameBranchMin, const char *pszGameBranchMax ) { return false; }
SteamAPICall_t Steam_UGC_Legacy021::SubmitItemUpdate( UGCUpdateHandle_t handle, const char *pchChangeNote ) { return k_uAPICallInvalid; }
EItemUpdateStatus Steam_UGC_Legacy021::GetItemUpdateProgress( UGCUpdateHandle_t handle, uint64 *punBytesProcessed, uint64* punBytesTotal ) { return (EItemUpdateStatus)0; }
SteamAPICall_t Steam_UGC_Legacy021::SetUserItemVote( PublishedFileId_t nPublishedFileID, bool bVoteUp ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy021::GetUserItemVote( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy021::AddItemToFavorites( AppId_t nAppId, PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy021::RemoveItemFromFavorites( AppId_t nAppId, PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy021::SubscribeItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy021::UnsubscribeItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
uint32 Steam_UGC_Legacy021::GetNumSubscribedItems( bool bIncludeLocallyDisabled ) { return 0; }
uint32 Steam_UGC_Legacy021::GetSubscribedItems( PublishedFileId_t* pvecPublishedFileID, uint32 cMaxEntries, bool bIncludeLocallyDisabled ) { return 0; }
uint32 Steam_UGC_Legacy021::GetItemState( PublishedFileId_t nPublishedFileID ) { return 0; }
bool Steam_UGC_Legacy021::GetItemInstallInfo( PublishedFileId_t nPublishedFileID, uint64 *punSizeOnDisk, char *pchFolder, uint32 cchFolderSize, uint32 *punTimeStamp ) { return false; }
bool Steam_UGC_Legacy021::GetItemDownloadInfo( PublishedFileId_t nPublishedFileID, uint64 *punBytesDownloaded, uint64 *punBytesTotal ) { return false; }
bool Steam_UGC_Legacy021::DownloadItem( PublishedFileId_t nPublishedFileID, bool bHighPriority ) { return false; }
bool Steam_UGC_Legacy021::BInitWorkshopForGameServer( DepotId_t unWorkshopDepotID, const char *pszFolder ) { return false; }
void Steam_UGC_Legacy021::SuspendDownloads( bool bSuspend ) {  }
SteamAPICall_t Steam_UGC_Legacy021::StartPlaytimeTracking( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy021::StopPlaytimeTracking( PublishedFileId_t *pvecPublishedFileID, uint32 unNumPublishedFileIDs ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy021::StopPlaytimeTrackingForAllItems() { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy021::AddDependency( PublishedFileId_t nParentPublishedFileID, PublishedFileId_t nChildPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy021::RemoveDependency( PublishedFileId_t nParentPublishedFileID, PublishedFileId_t nChildPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy021::AddAppDependency( PublishedFileId_t nPublishedFileID, AppId_t nAppID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy021::RemoveAppDependency( PublishedFileId_t nPublishedFileID, AppId_t nAppID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy021::GetAppDependencies( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
SteamAPICall_t Steam_UGC_Legacy021::DeleteItem( PublishedFileId_t nPublishedFileID ) { return k_uAPICallInvalid; }
bool Steam_UGC_Legacy021::ShowWorkshopEULA() { return false; }
SteamAPICall_t Steam_UGC_Legacy021::GetWorkshopEULAStatus() { return k_uAPICallInvalid; }
uint32 Steam_UGC_Legacy021::GetUserContentDescriptorPreferences( EUGCContentDescriptorID *pvecDescriptors, uint32 cMaxEntries ) { return 0; }
bool Steam_UGC_Legacy021::SetItemsDisabledLocally( PublishedFileId_t *pvecPublishedFileIDs, uint32 unNumPublishedFileIDs, bool bDisabledLocally ) { return false; }
bool Steam_UGC_Legacy021::SetSubscriptionsLoadOrder( PublishedFileId_t *pvecPublishedFileIDs, uint32 unNumPublishedFileIDs ) { return false; }
bool Steam_UGC_Legacy021::MarkDownloadedItemAsUnused( PublishedFileId_t nPublishedFileID ) { return false; }
uint32 Steam_UGC_Legacy021::GetNumDownloadedItems() { return 0; }
uint32 Steam_UGC_Legacy021::GetDownloadedItems( PublishedFileId_t *pvecPublishedFileIDs, uint32 cMaxEntries ) { return 0; }
