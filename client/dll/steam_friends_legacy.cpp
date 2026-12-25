#include "steam_friends.h"
#include "../sdk_includes/steam_api.h"
#include "steam_friends_legacy.h"

const char * Steam_Friends_Legacy001::GetPersonaName() { return real->GetPersonaName(); }
void Steam_Friends_Legacy001::SetPersonaName_old( const char *pchPersonaName ) { real->SetPersonaName_old(pchPersonaName); }
EPersonaState Steam_Friends_Legacy001::GetPersonaState() { return real->GetPersonaState(); }
void Steam_Friends_Legacy001::SetPersonaState( EPersonaState ePersonaState ) { (void)ePersonaState; /* no-op: modern Steam_Friends has no setter */ }
bool Steam_Friends_Legacy001::AddFriend( CSteamID steamIDFriend ) { return false; }
bool Steam_Friends_Legacy001::RemoveFriend( CSteamID steamIDFriend ) { return false; }
bool Steam_Friends_Legacy001::HasFriend( CSteamID steamIDFriend ) { return false; }
EFriendRelationship Steam_Friends_Legacy001::GetFriendRelationship( CSteamID steamIDFriend ) { return real->GetFriendRelationship(steamIDFriend); }
EPersonaState Steam_Friends_Legacy001::GetFriendPersonaState( CSteamID steamIDFriend ) { return real->GetFriendPersonaState(steamIDFriend); }
bool Steam_Friends_Legacy001::Deprecated_GetFriendGamePlayed( CSteamID steamIDFriend, int32 *pnGameID, uint32 *punGameIP, uint16 *pusGamePort ) { return false; }
const char * Steam_Friends_Legacy001::GetFriendPersonaName( CSteamID steamIDFriend ) { return real->GetFriendPersonaName(steamIDFriend); }
int32 Steam_Friends_Legacy001::AddFriendByName( const char *pchEmailOrAccountName ) { return 0; }
int Steam_Friends_Legacy001::GetFriendCount() { return real->GetFriendCount((int)k_EFriendFlagImmediate); }
CSteamID Steam_Friends_Legacy001::GetFriendByIndex( int iFriend ) { return real->GetFriendByIndex(iFriend, (int)k_EFriendFlagImmediate); }
bool Steam_Friends_Legacy001::SendMsgToFriend( CSteamID steamIDFriend, EChatEntryType eChatEntryType, const void *pvMsgBody, int cubMsgBody ) { return false; }
void Steam_Friends_Legacy001::SendMsgToFriend( CSteamID steamIDFriend, EChatEntryType eChatEntryType, const char *pchMsgBody ) {  }
void Steam_Friends_Legacy001::SetFriendRegValue( CSteamID steamIDFriend, const char *pchKey, const char *pchValue ) {  }
const char * Steam_Friends_Legacy001::GetFriendRegValue( CSteamID steamIDFriend, const char *pchKey ) { return NULL; }
const char * Steam_Friends_Legacy001::GetFriendPersonaNameHistory( CSteamID steamIDFriend, int iPersonaName ) { return real->GetFriendPersonaNameHistory(steamIDFriend,iPersonaName); }
int Steam_Friends_Legacy001::GetChatMessage( CSteamID steamIDFriend, int iChatID, void *pvData, int cubData, EChatEntryType *peChatEntryType ) { return 0; }
int Steam_Friends_Legacy001::GetChatIDOfChatHistoryStart( CSteamID steamIDFriend ) { return 0; }
void Steam_Friends_Legacy001::SetChatHistoryStart( CSteamID steamIDFriend, int iChatID ) {  }
void Steam_Friends_Legacy001::ClearChatHistory( CSteamID steamIDFriend ) {  }
bool Steam_Friends_Legacy001::InviteFriendByEmail( const char *pchEmailAccount ) { return false; }
int Steam_Friends_Legacy001::GetBlockedFriendCount() { return 0; }
bool Steam_Friends_Legacy001::GetFriendGamePlayed( CSteamID steamIDFriend, uint64 *pulGameID, uint32 *punGameIP, uint16 *pusGamePort ) { uint16 usQueryPort = 0; return real->GetFriendGamePlayed(steamIDFriend, pulGameID, punGameIP, pusGamePort, &usQueryPort); }
bool Steam_Friends_Legacy001::GetFriendGamePlayed2( CSteamID steamIDFriend, uint64 *pulGameID, uint32 *punGameIP, uint16 *pusGamePort, uint16 *pusQueryPort ) { return false; }

const char * Steam_Friends_Legacy002::GetPersonaName() { return real->GetPersonaName(); }
void Steam_Friends_Legacy002::SetPersonaName_old( const char *pchPersonaName ) { real->SetPersonaName_old(pchPersonaName); }
EPersonaState Steam_Friends_Legacy002::GetPersonaState() { return real->GetPersonaState(); }
void Steam_Friends_Legacy002::SetPersonaState( EPersonaState ePersonaState ) { (void)ePersonaState; /* no-op: modern Steam_Friends has no setter */ }
int Steam_Friends_Legacy002::GetFriendCount( int iFriendFlags ) { return real->GetFriendCount(iFriendFlags); }
CSteamID Steam_Friends_Legacy002::GetFriendByIndex( int iFriend, int iFriendFlags ) { return real->GetFriendByIndex(iFriend,iFriendFlags); }
EFriendRelationship Steam_Friends_Legacy002::GetFriendRelationship( CSteamID steamIDFriend ) { return real->GetFriendRelationship(steamIDFriend); }
EPersonaState Steam_Friends_Legacy002::GetFriendPersonaState( CSteamID steamIDFriend ) { return real->GetFriendPersonaState(steamIDFriend); }
const char * Steam_Friends_Legacy002::GetFriendPersonaName( CSteamID steamIDFriend ) { return real->GetFriendPersonaName(steamIDFriend); }
void Steam_Friends_Legacy002::SetFriendRegValue( CSteamID steamIDFriend, const char *pchKey, const char *pchValue ) {  }
const char * Steam_Friends_Legacy002::GetFriendRegValue( CSteamID steamIDFriend, const char *pchKey ) { return NULL; }
bool Steam_Friends_Legacy002::GetFriendGamePlayed( CSteamID steamIDFriend, uint64 *pulGameID, uint32 *punGameIP, uint16 *pusGamePort, uint16 *pusQueryPort ) { return real->GetFriendGamePlayed(steamIDFriend, pulGameID, punGameIP, pusGamePort, pusQueryPort); }
const char * Steam_Friends_Legacy002::GetFriendPersonaNameHistory( CSteamID steamIDFriend, int iPersonaName ) { return real->GetFriendPersonaNameHistory(steamIDFriend,iPersonaName); }
bool Steam_Friends_Legacy002::AddFriend( CSteamID steamIDFriend ) { return false; }
bool Steam_Friends_Legacy002::RemoveFriend( CSteamID steamIDFriend ) { return false; }
bool Steam_Friends_Legacy002::HasFriend( CSteamID steamIDFriend, int iFriendFlags ) { return false; }
int32 Steam_Friends_Legacy002::AddFriendByName( const char *pchEmailOrAccountName ) { return 0; }
bool Steam_Friends_Legacy002::InviteFriendByEmail( const char *pchEmailAccount ) { return false; }
int Steam_Friends_Legacy002::GetChatMessage( CSteamID steamIDFriend, int iChatID, void *pvData, int cubData, EChatEntryType *peChatEntryType ) { return 0; }
bool Steam_Friends_Legacy002::SendMsgToFriend( CSteamID steamIDFriend, EChatEntryType eChatEntryType, const void *pvMsgBody, int cubMsgBody ) { return false; }
int Steam_Friends_Legacy002::GetChatIDOfChatHistoryStart( CSteamID steamIDFriend ) { return 0; }
void Steam_Friends_Legacy002::SetChatHistoryStart( CSteamID steamIDFriend, int iChatID ) {  }
void Steam_Friends_Legacy002::ClearChatHistory( CSteamID steamIDFriend ) {  }
int Steam_Friends_Legacy002::GetClanCount() { return 0; }
CSteamID Steam_Friends_Legacy002::GetClanByIndex( int iClan ) { return CSteamID(); }
const char * Steam_Friends_Legacy002::GetClanName( CSteamID steamIDClan ) { return NULL; }
bool Steam_Friends_Legacy002::InviteFriendToClan( CSteamID steamIDFriend, CSteamID steamIDClan ) { return false; }
bool Steam_Friends_Legacy002::AcknowledgeInviteToClan( CSteamID steamIDClan, bool bAcceptOrDenyClanInvite ) { return false; }
int Steam_Friends_Legacy002::GetFriendCountFromSource( CSteamID steamIDSource ) { return 0; }
CSteamID Steam_Friends_Legacy002::GetFriendFromSourceByIndex( CSteamID steamIDSource, int iFriend ) { return CSteamID(); }

const char * Steam_Friends_Legacy018::GetPersonaName() { return real->GetPersonaName(); }
EPersonaState Steam_Friends_Legacy018::GetPersonaState() { return real->GetPersonaState(); }
int Steam_Friends_Legacy018::GetFriendCount( int iFriendFlags ) { return real->GetFriendCount(iFriendFlags); }
CSteamID Steam_Friends_Legacy018::GetFriendByIndex( int iFriend, int iFriendFlags ) { return real->GetFriendByIndex(iFriend,iFriendFlags); }
EFriendRelationship Steam_Friends_Legacy018::GetFriendRelationship( CSteamID steamIDFriend ) { return real->GetFriendRelationship(steamIDFriend); }
EPersonaState Steam_Friends_Legacy018::GetFriendPersonaState( CSteamID steamIDFriend ) { return real->GetFriendPersonaState(steamIDFriend); }
const char * Steam_Friends_Legacy018::GetFriendPersonaName( CSteamID steamIDFriend ) { return real->GetFriendPersonaName(steamIDFriend); }
bool Steam_Friends_Legacy018::GetFriendGamePlayed( CSteamID steamIDFriend, FriendGameInfo_t *pFriendGameInfo ) { return real->GetFriendGamePlayed(steamIDFriend,pFriendGameInfo); }
const char * Steam_Friends_Legacy018::GetFriendPersonaNameHistory( CSteamID steamIDFriend, int iPersonaName ) { return real->GetFriendPersonaNameHistory(steamIDFriend,iPersonaName); }
int Steam_Friends_Legacy018::GetFriendSteamLevel( CSteamID steamIDFriend ) { return 0; }
const char * Steam_Friends_Legacy018::GetPlayerNickname( CSteamID steamIDPlayer ) { return NULL; }
int Steam_Friends_Legacy018::GetFriendsGroupCount() { return 0; }
FriendsGroupID_t Steam_Friends_Legacy018::GetFriendsGroupIDByIndex( int iFG ) { return 0; }
const char * Steam_Friends_Legacy018::GetFriendsGroupName( FriendsGroupID_t friendsGroupID ) { return NULL; }
int Steam_Friends_Legacy018::GetFriendsGroupMembersCount( FriendsGroupID_t friendsGroupID ) { return 0; }
void Steam_Friends_Legacy018::GetFriendsGroupMembersList( FriendsGroupID_t friendsGroupID, CSteamID *pOutSteamIDMembers, int nMembersCount ) {  }
bool Steam_Friends_Legacy018::HasFriend( CSteamID steamIDFriend, int iFriendFlags ) { return false; }
int Steam_Friends_Legacy018::GetClanCount() { return 0; }
CSteamID Steam_Friends_Legacy018::GetClanByIndex( int iClan ) { return CSteamID(); }
const char * Steam_Friends_Legacy018::GetClanName( CSteamID steamIDClan ) { return NULL; }
const char * Steam_Friends_Legacy018::GetClanTag( CSteamID steamIDClan ) { return NULL; }
bool Steam_Friends_Legacy018::GetClanActivityCounts( CSteamID steamIDClan, int *pnOnline, int *pnInGame, int *pnChatting ) { return false; }
SteamAPICall_t Steam_Friends_Legacy018::DownloadClanActivityCounts( CSteamID *psteamIDClans, int cClansToRequest ) { return 0; }
int Steam_Friends_Legacy018::GetFriendCountFromSource( CSteamID steamIDSource ) { return 0; }
CSteamID Steam_Friends_Legacy018::GetFriendFromSourceByIndex( CSteamID steamIDSource, int iFriend ) { return CSteamID(); }
bool Steam_Friends_Legacy018::IsUserInSource( CSteamID steamIDUser, CSteamID steamIDSource ) { return false; }
void Steam_Friends_Legacy018::SetInGameVoiceSpeaking( CSteamID steamIDUser, bool bSpeaking ) {  }
void Steam_Friends_Legacy018::ActivateGameOverlay( const char *pchDialog ) {  }
void Steam_Friends_Legacy018::ActivateGameOverlayToUser( const char *pchDialog, CSteamID steamID ) {  }
void Steam_Friends_Legacy018::ActivateGameOverlayToWebPage( const char *pchURL, EActivateGameOverlayToWebPageMode eMode ) {  }
void Steam_Friends_Legacy018::ActivateGameOverlayToStore( AppId_t nAppID, EOverlayToStoreFlag eFlag ) {  }
void Steam_Friends_Legacy018::SetPlayedWith( CSteamID steamIDUserPlayedWith ) {  }
void Steam_Friends_Legacy018::ActivateGameOverlayInviteDialog( CSteamID steamIDLobby ) {  }
int Steam_Friends_Legacy018::GetSmallFriendAvatar( CSteamID steamIDFriend ) { return 0; }
int Steam_Friends_Legacy018::GetMediumFriendAvatar( CSteamID steamIDFriend ) { return 0; }
int Steam_Friends_Legacy018::GetLargeFriendAvatar( CSteamID steamIDFriend ) { return 0; }
bool Steam_Friends_Legacy018::RequestUserInformation( CSteamID steamIDUser, bool bRequireNameOnly ) { return false; }
SteamAPICall_t Steam_Friends_Legacy018::RequestClanOfficerList( CSteamID steamIDClan ) { return 0; }
CSteamID Steam_Friends_Legacy018::GetClanOwner( CSteamID steamIDClan ) { return CSteamID(); }
int Steam_Friends_Legacy018::GetClanOfficerCount( CSteamID steamIDClan ) { return 0; }
CSteamID Steam_Friends_Legacy018::GetClanOfficerByIndex( CSteamID steamIDClan, int iOfficer ) { return CSteamID(); }
bool Steam_Friends_Legacy018::SetRichPresence( const char *pchKey, const char *pchValue ) { return false; }
void Steam_Friends_Legacy018::ClearRichPresence() {  }
const char * Steam_Friends_Legacy018::GetFriendRichPresence( CSteamID steamIDFriend, const char *pchKey ) { return NULL; }
int Steam_Friends_Legacy018::GetFriendRichPresenceKeyCount( CSteamID steamIDFriend ) { return 0; }
const char * Steam_Friends_Legacy018::GetFriendRichPresenceKeyByIndex( CSteamID steamIDFriend, int iKey ) { return NULL; }
void Steam_Friends_Legacy018::RequestFriendRichPresence( CSteamID steamIDFriend ) {  }
bool Steam_Friends_Legacy018::InviteUserToGame( CSteamID steamIDFriend, const char *pchConnectString ) { return false; }
int Steam_Friends_Legacy018::GetCoplayFriendCount() { return 0; }
CSteamID Steam_Friends_Legacy018::GetCoplayFriend( int iCoplayFriend ) { return CSteamID(); }
int Steam_Friends_Legacy018::GetFriendCoplayTime( CSteamID steamIDFriend ) { return 0; }
AppId_t Steam_Friends_Legacy018::GetFriendCoplayGame( CSteamID steamIDFriend ) { return 0; }
SteamAPICall_t Steam_Friends_Legacy018::JoinClanChatRoom( CSteamID steamIDClan ) { return 0; }
bool Steam_Friends_Legacy018::LeaveClanChatRoom( CSteamID steamIDClan ) { return false; }
int Steam_Friends_Legacy018::GetClanChatMemberCount( CSteamID steamIDClan ) { return 0; }
CSteamID Steam_Friends_Legacy018::GetChatMemberByIndex( CSteamID steamIDClan, int iUser ) { return CSteamID(); }
bool Steam_Friends_Legacy018::SendClanChatMessage( CSteamID steamIDClanChat, const char *pchText ) { return false; }
int Steam_Friends_Legacy018::GetClanChatMessage( CSteamID steamIDClanChat, int iMessage, void *prgchText, int cchTextMax, EChatEntryType *peChatEntryType, CSteamID *psteamidChatter ) { return 0; }
bool Steam_Friends_Legacy018::IsClanChatAdmin( CSteamID steamIDClanChat, CSteamID steamIDUser ) { return false; }
bool Steam_Friends_Legacy018::IsClanChatWindowOpenInSteam( CSteamID steamIDClanChat ) { return false; }
bool Steam_Friends_Legacy018::OpenClanChatWindowInSteam( CSteamID steamIDClanChat ) { return false; }
bool Steam_Friends_Legacy018::CloseClanChatWindowInSteam( CSteamID steamIDClanChat ) { return false; }
bool Steam_Friends_Legacy018::SetListenForFriendsMessages( bool bInterceptEnabled ) { return false; }
bool Steam_Friends_Legacy018::ReplyToFriendMessage( CSteamID steamIDFriend, const char *pchMsgToSend ) { return false; }
int Steam_Friends_Legacy018::GetFriendMessage( CSteamID steamIDFriend, int iMessageID, void *pvData, int cubData, EChatEntryType *peChatEntryType ) { return 0; }
SteamAPICall_t Steam_Friends_Legacy018::GetFollowerCount( CSteamID steamID ) { return 0; }
SteamAPICall_t Steam_Friends_Legacy018::IsFollowing( CSteamID steamID ) { return 0; }
SteamAPICall_t Steam_Friends_Legacy018::EnumerateFollowingList( uint32 unStartIndex ) { return 0; }
bool Steam_Friends_Legacy018::IsClanPublic( CSteamID steamIDClan ) { return false; }
bool Steam_Friends_Legacy018::IsClanOfficialGameGroup( CSteamID steamIDClan ) { return false; }
int Steam_Friends_Legacy018::GetNumChatsWithUnreadPriorityMessages() { return 0; }
void Steam_Friends_Legacy018::ActivateGameOverlayRemotePlayTogetherInviteDialog( CSteamID steamIDLobby ) {  }
bool Steam_Friends_Legacy018::RegisterProtocolInOverlayBrowser( const char *pchProtocol ) { return false; }
void Steam_Friends_Legacy018::ActivateGameOverlayInviteDialogConnectString( const char *pchConnectString ) {  }
SteamAPICall_t Steam_Friends_Legacy018::RequestEquippedProfileItems( CSteamID steamID ) { return 0; }
bool Steam_Friends_Legacy018::BHasEquippedProfileItem( CSteamID steamID, ECommunityProfileItemType itemType ) { return false; }
const char * Steam_Friends_Legacy018::GetProfileItemPropertyString( CSteamID steamID, ECommunityProfileItemType itemType, ECommunityProfileItemProperty prop ) { return NULL; }
uint32 Steam_Friends_Legacy018::GetProfileItemPropertyUint( CSteamID steamID, ECommunityProfileItemType itemType, ECommunityProfileItemProperty prop ) { return 0; }
