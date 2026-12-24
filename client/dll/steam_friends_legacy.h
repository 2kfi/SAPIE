#ifndef SAPIE_FRIENDS_LEGACY_H
#define SAPIE_FRIENDS_LEGACY_H
#include "steam_friends.h"
#include "../sdk_includes/isteamfriends001.h"
#include "../sdk_includes/isteamfriends002.h"
#include "../sdk_includes/isteamfriends018.h"

class Steam_Friends_Legacy001 : public ISteamFriends001 {
    Steam_Friends *real;
public:
    explicit Steam_Friends_Legacy001(Steam_Friends *r) : real(r) {}
    const char * GetPersonaName();
    void SetPersonaName_old( const char *pchPersonaName );
    EPersonaState GetPersonaState();
    void SetPersonaState( EPersonaState ePersonaState );
    bool AddFriend( CSteamID steamIDFriend );
    bool RemoveFriend( CSteamID steamIDFriend );
    bool HasFriend( CSteamID steamIDFriend );
    EFriendRelationship GetFriendRelationship( CSteamID steamIDFriend );
    EPersonaState GetFriendPersonaState( CSteamID steamIDFriend );
    bool Deprecated_GetFriendGamePlayed( CSteamID steamIDFriend, int32 *pnGameID, uint32 *punGameIP, uint16 *pusGamePort );
    const char * GetFriendPersonaName( CSteamID steamIDFriend );
    int32 AddFriendByName( const char *pchEmailOrAccountName );
    int GetFriendCount();
    CSteamID GetFriendByIndex( int iFriend );
    bool SendMsgToFriend( CSteamID steamIDFriend, EChatEntryType eChatEntryType, const void *pvMsgBody, int cubMsgBody );
    void SendMsgToFriend( CSteamID steamIDFriend, EChatEntryType eChatEntryType, const char *pchMsgBody );
    void SetFriendRegValue( CSteamID steamIDFriend, const char *pchKey, const char *pchValue );
    const char * GetFriendRegValue( CSteamID steamIDFriend, const char *pchKey );
    const char * GetFriendPersonaNameHistory( CSteamID steamIDFriend, int iPersonaName );
    int GetChatMessage( CSteamID steamIDFriend, int iChatID, void *pvData, int cubData, EChatEntryType *peChatEntryType );
    int GetChatIDOfChatHistoryStart( CSteamID steamIDFriend );
    void SetChatHistoryStart( CSteamID steamIDFriend, int iChatID );
    void ClearChatHistory( CSteamID steamIDFriend );
    bool InviteFriendByEmail( const char *pchEmailAccount );
    int GetBlockedFriendCount();
    bool GetFriendGamePlayed( CSteamID steamIDFriend, uint64 *pulGameID, uint32 *punGameIP, uint16 *pusGamePort );
    bool GetFriendGamePlayed2( CSteamID steamIDFriend, uint64 *pulGameID, uint32 *punGameIP, uint16 *pusGamePort, uint16 *pusQueryPort );
};

class Steam_Friends_Legacy002 : public ISteamFriends002 {
    Steam_Friends *real;
public:
    explicit Steam_Friends_Legacy002(Steam_Friends *r) : real(r) {}
    const char * GetPersonaName();
    void SetPersonaName_old( const char *pchPersonaName );
    EPersonaState GetPersonaState();
    void SetPersonaState( EPersonaState ePersonaState );
    int GetFriendCount( int iFriendFlags );
    CSteamID GetFriendByIndex( int iFriend, int iFriendFlags );
    EFriendRelationship GetFriendRelationship( CSteamID steamIDFriend );
    EPersonaState GetFriendPersonaState( CSteamID steamIDFriend );
    const char * GetFriendPersonaName( CSteamID steamIDFriend );
    void SetFriendRegValue( CSteamID steamIDFriend, const char *pchKey, const char *pchValue );
    const char * GetFriendRegValue( CSteamID steamIDFriend, const char *pchKey );
    bool GetFriendGamePlayed( CSteamID steamIDFriend, uint64 *pulGameID, uint32 *punGameIP, uint16 *pusGamePort, uint16 *pusQueryPort );
    const char * GetFriendPersonaNameHistory( CSteamID steamIDFriend, int iPersonaName );
    bool AddFriend( CSteamID steamIDFriend );
    bool RemoveFriend( CSteamID steamIDFriend );
    bool HasFriend( CSteamID steamIDFriend, int iFriendFlags );
    int32 AddFriendByName( const char *pchEmailOrAccountName );
    bool InviteFriendByEmail( const char *pchEmailAccount );
    int GetChatMessage( CSteamID steamIDFriend, int iChatID, void *pvData, int cubData, EChatEntryType *peChatEntryType );
    bool SendMsgToFriend( CSteamID steamIDFriend, EChatEntryType eChatEntryType, const void *pvMsgBody, int cubMsgBody );
    int GetChatIDOfChatHistoryStart( CSteamID steamIDFriend );
    void SetChatHistoryStart( CSteamID steamIDFriend, int iChatID );
    void ClearChatHistory( CSteamID steamIDFriend );
    int GetClanCount();
    CSteamID GetClanByIndex( int iClan );
    const char * GetClanName( CSteamID steamIDClan );
    bool InviteFriendToClan( CSteamID steamIDFriend, CSteamID steamIDClan );
    bool AcknowledgeInviteToClan( CSteamID steamIDClan, bool bAcceptOrDenyClanInvite );
    int GetFriendCountFromSource( CSteamID steamIDSource );
    CSteamID GetFriendFromSourceByIndex( CSteamID steamIDSource, int iFriend );
};

class Steam_Friends_Legacy018 : public ISteamFriends018 {
    Steam_Friends *real;
public:
    explicit Steam_Friends_Legacy018(Steam_Friends *r) : real(r) {}
    const char * GetPersonaName();
    EPersonaState GetPersonaState();
    int GetFriendCount( int iFriendFlags );
    CSteamID GetFriendByIndex( int iFriend, int iFriendFlags );
    EFriendRelationship GetFriendRelationship( CSteamID steamIDFriend );
    EPersonaState GetFriendPersonaState( CSteamID steamIDFriend );
    const char * GetFriendPersonaName( CSteamID steamIDFriend );
    bool GetFriendGamePlayed( CSteamID steamIDFriend, FriendGameInfo_t *pFriendGameInfo );
    const char * GetFriendPersonaNameHistory( CSteamID steamIDFriend, int iPersonaName );
    int GetFriendSteamLevel( CSteamID steamIDFriend );
    const char * GetPlayerNickname( CSteamID steamIDPlayer );
    int GetFriendsGroupCount();
    FriendsGroupID_t GetFriendsGroupIDByIndex( int iFG );
    const char * GetFriendsGroupName( FriendsGroupID_t friendsGroupID );
    int GetFriendsGroupMembersCount( FriendsGroupID_t friendsGroupID );
    void GetFriendsGroupMembersList( FriendsGroupID_t friendsGroupID, CSteamID *pOutSteamIDMembers, int nMembersCount );
    bool HasFriend( CSteamID steamIDFriend, int iFriendFlags );
    int GetClanCount();
    CSteamID GetClanByIndex( int iClan );
    const char * GetClanName( CSteamID steamIDClan );
    const char * GetClanTag( CSteamID steamIDClan );
    bool GetClanActivityCounts( CSteamID steamIDClan, int *pnOnline, int *pnInGame, int *pnChatting );
    SteamAPICall_t DownloadClanActivityCounts( CSteamID *psteamIDClans, int cClansToRequest );
    int GetFriendCountFromSource( CSteamID steamIDSource );
    CSteamID GetFriendFromSourceByIndex( CSteamID steamIDSource, int iFriend );
    bool IsUserInSource( CSteamID steamIDUser, CSteamID steamIDSource );
    void SetInGameVoiceSpeaking( CSteamID steamIDUser, bool bSpeaking );
    void ActivateGameOverlay( const char *pchDialog );
    void ActivateGameOverlayToUser( const char *pchDialog, CSteamID steamID );
    void ActivateGameOverlayToWebPage( const char *pchURL, EActivateGameOverlayToWebPageMode eMode );
    void ActivateGameOverlayToStore( AppId_t nAppID, EOverlayToStoreFlag eFlag );
    void SetPlayedWith( CSteamID steamIDUserPlayedWith );
    void ActivateGameOverlayInviteDialog( CSteamID steamIDLobby );
    int GetSmallFriendAvatar( CSteamID steamIDFriend );
    int GetMediumFriendAvatar( CSteamID steamIDFriend );
    int GetLargeFriendAvatar( CSteamID steamIDFriend );
    bool RequestUserInformation( CSteamID steamIDUser, bool bRequireNameOnly );
    SteamAPICall_t RequestClanOfficerList( CSteamID steamIDClan );
    CSteamID GetClanOwner( CSteamID steamIDClan );
    int GetClanOfficerCount( CSteamID steamIDClan );
    CSteamID GetClanOfficerByIndex( CSteamID steamIDClan, int iOfficer );
    bool SetRichPresence( const char *pchKey, const char *pchValue );
    void ClearRichPresence();
    const char * GetFriendRichPresence( CSteamID steamIDFriend, const char *pchKey );
    int GetFriendRichPresenceKeyCount( CSteamID steamIDFriend );
    const char * GetFriendRichPresenceKeyByIndex( CSteamID steamIDFriend, int iKey );
    void RequestFriendRichPresence( CSteamID steamIDFriend );
    bool InviteUserToGame( CSteamID steamIDFriend, const char *pchConnectString );
    int GetCoplayFriendCount();
    CSteamID GetCoplayFriend( int iCoplayFriend );
    int GetFriendCoplayTime( CSteamID steamIDFriend );
    AppId_t GetFriendCoplayGame( CSteamID steamIDFriend );
    SteamAPICall_t JoinClanChatRoom( CSteamID steamIDClan );
    bool LeaveClanChatRoom( CSteamID steamIDClan );
    int GetClanChatMemberCount( CSteamID steamIDClan );
    CSteamID GetChatMemberByIndex( CSteamID steamIDClan, int iUser );
    bool SendClanChatMessage( CSteamID steamIDClanChat, const char *pchText );
    int GetClanChatMessage( CSteamID steamIDClanChat, int iMessage, void *prgchText, int cchTextMax, EChatEntryType *peChatEntryType, CSteamID *psteamidChatter );
    bool IsClanChatAdmin( CSteamID steamIDClanChat, CSteamID steamIDUser );
    bool IsClanChatWindowOpenInSteam( CSteamID steamIDClanChat );
    bool OpenClanChatWindowInSteam( CSteamID steamIDClanChat );
    bool CloseClanChatWindowInSteam( CSteamID steamIDClanChat );
    bool SetListenForFriendsMessages( bool bInterceptEnabled );
    bool ReplyToFriendMessage( CSteamID steamIDFriend, const char *pchMsgToSend );
    int GetFriendMessage( CSteamID steamIDFriend, int iMessageID, void *pvData, int cubData, EChatEntryType *peChatEntryType );
    SteamAPICall_t GetFollowerCount( CSteamID steamID );
    SteamAPICall_t IsFollowing( CSteamID steamID );
    SteamAPICall_t EnumerateFollowingList( uint32 unStartIndex );
    bool IsClanPublic( CSteamID steamIDClan );
    bool IsClanOfficialGameGroup( CSteamID steamIDClan );
    int GetNumChatsWithUnreadPriorityMessages();
    void ActivateGameOverlayRemotePlayTogetherInviteDialog( CSteamID steamIDLobby );
    bool RegisterProtocolInOverlayBrowser( const char *pchProtocol );
    void ActivateGameOverlayInviteDialogConnectString( const char *pchConnectString );
    SteamAPICall_t RequestEquippedProfileItems( CSteamID steamID );
    bool BHasEquippedProfileItem( CSteamID steamID, ECommunityProfileItemType itemType );
    const char * GetProfileItemPropertyString( CSteamID steamID, ECommunityProfileItemType itemType, ECommunityProfileItemProperty prop );
    uint32 GetProfileItemPropertyUint( CSteamID steamID, ECommunityProfileItemType itemType, ECommunityProfileItemProperty prop );
};

#endif // SAPIE_FRIENDS_LEGACY_H