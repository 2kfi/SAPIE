/* Tier B: legacy interface call-through dispatch test.
 *
 * Goes through SteamAPI_Init + ISteamClient (CreateSteamPipe /
 * ConnectToGlobalUser), requests historical interface versions, and calls
 * methods through the historical header pointers. Expected returns are the
 * adapters' safe defaults, except SteamFriends001 GetPersonaName /
 * GetPersonaState which delegate to the modern implementation
 * (steam_friends_legacy.cpp:5,7) and must equal the modern values; that is
 * safe only because SteamAPI_Init created the real implementation.
 * Adapters are never instantiated directly in this test.
 */

#include <steam_api.h>

#include "../sdk_includes/isteamfriends001.h"
#include "../sdk_includes/isteamnetworkingsockets010.h"
#include "../sdk_includes/isteamnetworkingsockets013.h"
#include "../sdk_includes/isteamremoteplay002.h"
#include "../sdk_includes/isteamugc011.h"
#include "../sdk_includes/isteamugc018.h"
#include "../sdk_includes/isteamuser001.h"
#include "../sdk_includes/isteamuser008.h"

#include <cstdio>
#include <cstring>

static int failures = 0;

static void check(const char *name, bool ok)
{
    printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) ++failures;
}

int main()
{
    if (!SteamAPI_Init()) {
        printf("FAIL: SteamAPI_Init returned false\n");
        return 2;
    }

    /* Request the modern client explicitly: the flat SteamClient() export
     * routes through steam_interfaces.txt's old_client, which need not be
     * the ISteamClient (020) layout used below. */
    ISteamClient *client = static_cast<ISteamClient *>(
        SteamInternal_CreateInterface("SteamClient020"));
    check("SteamClient020 interface non-NULL", client != NULL);
    if (!client) {
        printf("FAIL: %d check(s) failed\n", failures);
        SteamAPI_Shutdown();
        return 1;
    }

    HSteamPipe pipe = client->CreateSteamPipe();
    check("CreateSteamPipe returns non-zero pipe", pipe != 0);
    HSteamUser user = pipe ? client->ConnectToGlobalUser(pipe) : 0;
    check("ConnectToGlobalUser returns non-zero user", user != 0);
    if (!pipe || !user) {
        printf("FAIL: %d check(s) failed\n", failures);
        SteamAPI_Shutdown();
        return 1;
    }

    SteamNetworkingIPAddr addr = {};
    SteamParamStringArray_t tags = {};
    tags.m_ppStrings = NULL;
    tags.m_nNumStrings = 0;

    /* SteamNetworkingSockets010 (steam_networkingsockets_legacy.cpp:5-50,
     * all safe defaults; never deref the result handles). */
    {
        void *raw = client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets010");
        ISteamNetworkingSockets010 *sockets010 =
            reinterpret_cast<ISteamNetworkingSockets010 *>(raw);
        check("SteamNetworkingSockets010 interface non-NULL", sockets010 != NULL);
        check("Sockets010::CreateListenSocketIP == 0",
              sockets010 && sockets010->CreateListenSocketIP(addr, 0, NULL) == 0);
        check("Sockets010::CloseConnection == false",
              sockets010 && !sockets010->CloseConnection(0, 0, "legacy_dispatch_test", false));
        int64 sentinel = 4242;
        if (sockets010) sockets010->SendMessages(0, NULL, &sentinel);
        check("Sockets010::SendMessages (3-arg, slot 12) is a no-op", sockets010 && sentinel == 4242);
    }

    /* SteamNetworkingSockets013: same safe defaults
     * (steam_networkingsockets_legacy.cpp:52-98); slot 12 SendMessages
     * takes a 4th bDeleteFailedMessages argument. */
    {
        void *raw = client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets013");
        ISteamNetworkingSockets013 *sockets013 =
            reinterpret_cast<ISteamNetworkingSockets013 *>(raw);
        check("SteamNetworkingSockets013 interface non-NULL", sockets013 != NULL);
        check("Sockets013::CreateListenSocketIP == 0",
              sockets013 && sockets013->CreateListenSocketIP(addr, 0, NULL) == 0);
        check("Sockets013::GetHostedDedicatedServerPort == 0",
              sockets013 && sockets013->GetHostedDedicatedServerPort() == 0);
        int64 sentinel = 4242;
        if (sockets013) sockets013->SendMessages(0, NULL, &sentinel, false);
        check("Sockets013::SendMessages (4-arg, slot 12) is a no-op", sockets013 && sentinel == 4242);
    }

    /* STEAMUGC_INTERFACE_VERSION011 (steam_ugc_legacy.cpp:5-79). */
    {
        ISteamUGC *raw = client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION011");
        ISteamUGC011 *ugc011 = reinterpret_cast<ISteamUGC011 *>(raw);
        check("STEAMUGC_INTERFACE_VERSION011 interface non-NULL", ugc011 != NULL);
        check("UGC011::GetNumSubscribedItems == 0", ugc011 && ugc011->GetNumSubscribedItems() == 0);
        check("UGC011::GetItemState == 0", ugc011 && ugc011->GetItemState(0) == 0);
        check("UGC011::SetItemTags (2-arg) == false", ugc011 && !ugc011->SetItemTags(0, &tags));
    }

    /* STEAMUGC_INTERFACE_VERSION018 (steam_ugc_legacy.cpp:81-170);
     * SetItemTags at slot 48 takes a 3rd bAllowAdminTags argument. */
    {
        ISteamUGC *raw = client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION018");
        ISteamUGC018 *ugc018 = reinterpret_cast<ISteamUGC018 *>(raw);
        check("STEAMUGC_INTERFACE_VERSION018 interface non-NULL", ugc018 != NULL);
        check("UGC018::GetNumSubscribedItems == 0", ugc018 && ugc018->GetNumSubscribedItems() == 0);
        check("UGC018::GetQueryUGCNumTags == 0", ugc018 && ugc018->GetQueryUGCNumTags(0, 0) == 0);
        check("UGC018::SetItemTags (3-arg, slot 48) == false",
              ugc018 && !ugc018->SetItemTags(0, &tags, false));
    }

    /* SteamUser001 (steam_user_legacy.cpp:5-148). */
    {
        ISteamUser *raw = client->GetISteamUser(user, pipe, "SteamUser001");
        ISteamUser001 *user001 = reinterpret_cast<ISteamUser001 *>(raw);
        check("SteamUser001 interface non-NULL", user001 != NULL);
        check("User001::BLoggedOn == false", user001 && !user001->BLoggedOn());
        check("User001::BConnected == false", user001 && !user001->BConnected());
        check("User001::ProcessCall == 0", user001 && user001->ProcessCall(0) == 0);
    }

    /* SteamUser008 (steam_user_legacy.cpp:150-190). */
    {
        ISteamUser *raw = client->GetISteamUser(user, pipe, "SteamUser008");
        ISteamUser008 *user008 = reinterpret_cast<ISteamUser008 *>(raw);
        check("SteamUser008 interface non-NULL", user008 != NULL);
        check("User008::GetHSteamUser == 0", user008 && user008->GetHSteamUser() == 0);
        check("User008::BLoggedOn == false", user008 && !user008->BLoggedOn());
        check("User008::GetSteamID == invalid (0)",
              user008 && user008->GetSteamID().ConvertToUint64() == 0);
    }

    /* STEAMREMOTEPLAY_INTERFACE_VERSION002 (steam_remoteplay_legacy.cpp:5-12). */
    {
        ISteamRemotePlay *raw =
            client->GetISteamRemotePlay(user, pipe, "STEAMREMOTEPLAY_INTERFACE_VERSION002");
        ISteamRemotePlay002 *remoteplay002 = reinterpret_cast<ISteamRemotePlay002 *>(raw);
        check("STEAMREMOTEPLAY_INTERFACE_VERSION002 interface non-NULL", remoteplay002 != NULL);
        check("RemotePlay002::GetSessionCount == 0", remoteplay002 && remoteplay002->GetSessionCount() == 0);
        const char *session_name = remoteplay002 ? remoteplay002->GetSessionClientName(0) : NULL;
        check("RemotePlay002::GetSessionClientName == \"\"",
              session_name != NULL && session_name[0] == '\0');
        check("RemotePlay002::BStartRemotePlayTogether == false",
              remoteplay002 && !remoteplay002->BStartRemotePlayTogether(false));
    }

    /* SteamFriends001 (steam_friends_legacy.cpp:5-31): GetPersonaName and
     * GetPersonaState delegate to the modern implementation; the rest of
     * the methods called here are safe defaults. */
    {
        ISteamFriends *raw = client->GetISteamFriends(user, pipe, "SteamFriends001");
        ISteamFriends001 *friends001 = reinterpret_cast<ISteamFriends001 *>(raw);
        ISteamFriends *modern =
            client->GetISteamFriends(user, pipe, STEAMFRIENDS_INTERFACE_VERSION);
        check("SteamFriends001 interface non-NULL", friends001 != NULL);
        check("modern SteamFriends interface non-NULL", modern != NULL);

        const char *legacy_name = friends001 ? friends001->GetPersonaName() : NULL;
        const char *modern_name = modern ? modern->GetPersonaName() : NULL;
        check("Friends001::GetPersonaName equals modern",
              legacy_name != NULL && modern_name != NULL && strcmp(legacy_name, modern_name) == 0);
        check("Friends001::GetPersonaState equals modern",
              friends001 && modern && friends001->GetPersonaState() == modern->GetPersonaState());
        check("Friends001::AddFriend == false",
              friends001 && !friends001->AddFriend(CSteamID()));
        check("Friends001::GetBlockedFriendCount == 0",
              friends001 && friends001->GetBlockedFriendCount() == 0);
        check("Friends001::GetFriendRegValue == NULL",
              friends001 && friends001->GetFriendRegValue(CSteamID(), "legacy_dispatch_test") == NULL);
    }

    /* Unsupported versions must return NULL (steam_client.cpp:
     * SteamUser002 at 396-402, SteamApps009 at 978-980,
     * RemotePlay003 at 1532-1535). */
    check("SteamUser002 returns NULL",
          client->GetISteamUser(user, pipe, "SteamUser002") == NULL);
    check("STEAMAPPS_INTERFACE_VERSION009 returns NULL",
          client->GetISteamApps(user, pipe, "STEAMAPPS_INTERFACE_VERSION009") == NULL);
    check("STEAMREMOTEPLAY_INTERFACE_VERSION003 returns NULL",
          client->GetISteamRemotePlay(user, pipe, "STEAMREMOTEPLAY_INTERFACE_VERSION003") == NULL);
    check("SteamMatchMaking001 returns NULL (no verified historical layout)",
          client->GetISteamMatchmaking(user, pipe, "SteamMatchMaking001") == NULL);
    check("generic SteamMatchMaking001 returns NULL",
          client->GetISteamGenericInterface(user, pipe, "SteamMatchMaking001") == NULL);
    check("SteamUtils001 returns NULL (no verified historical layout)",
          client->GetISteamUtils(pipe, "SteamUtils001") == NULL);
    check("generic SteamUtils001 returns NULL",
          client->GetISteamGenericInterface(user, pipe, "SteamUtils001") == NULL);
    check("SteamInput007 returns NULL (no verified historical layout)",
          client->GetISteamInput(user, pipe, "SteamInput007") == NULL);

    /* Every current ISteamClient direct factory must reject null and
     * malformed versions. This catches accidental family-prefix fallbacks
     * independently of the shared matcher unit test. */
#define CHECK_NULL_VERSION(label, expression) check(label, (expression) == NULL)
    CHECK_NULL_VERSION("GetISteamUser rejects null", client->GetISteamUser(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamGameServer rejects null", client->GetISteamGameServer(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamFriends rejects null", client->GetISteamFriends(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamUtils rejects null", client->GetISteamUtils(pipe, NULL));
    CHECK_NULL_VERSION("GetISteamMatchmaking rejects null", client->GetISteamMatchmaking(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamMatchmakingServers rejects null", client->GetISteamMatchmakingServers(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamGenericInterface rejects null", client->GetISteamGenericInterface(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamUserStats rejects null", client->GetISteamUserStats(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamGameServerStats rejects null", client->GetISteamGameServerStats(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamApps rejects null", client->GetISteamApps(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamNetworking rejects null", client->GetISteamNetworking(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamRemoteStorage rejects null", client->GetISteamRemoteStorage(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamScreenshots rejects null", client->GetISteamScreenshots(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamGameSearch rejects null", client->GetISteamGameSearch(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamHTTP rejects null", client->GetISteamHTTP(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamController rejects null", client->GetISteamController(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamUGC rejects null", client->GetISteamUGC(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamAppList rejects null", client->GetISteamAppList(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamMusic rejects null", client->GetISteamMusic(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamMusicRemote rejects null", client->GetISteamMusicRemote(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamHTMLSurface rejects null", client->GetISteamHTMLSurface(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamInventory rejects null", client->GetISteamInventory(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamVideo rejects null", client->GetISteamVideo(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamParentalSettings rejects null", client->GetISteamParentalSettings(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamInput rejects null", client->GetISteamInput(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamParties rejects null", client->GetISteamParties(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamRemotePlay rejects null", client->GetISteamRemotePlay(user, pipe, NULL));
    CHECK_NULL_VERSION("SteamInternal_CreateInterface rejects null", SteamInternal_CreateInterface(NULL));
    CHECK_NULL_VERSION("SteamInternal_CreateInterface rejects unknown client version", SteamInternal_CreateInterface("SteamClient999"));
    CHECK_NULL_VERSION("SteamInternal_CreateInterface rejects malformed client version", SteamInternal_CreateInterface("SteamClient020-extra"));
    CHECK_NULL_VERSION("SteamInternal_FindOrCreateUserInterface rejects null", SteamInternal_FindOrCreateUserInterface(user, NULL));
    CHECK_NULL_VERSION("SteamInternal_FindOrCreateGameServerInterface rejects null", SteamInternal_FindOrCreateGameServerInterface(user, NULL));
    CHECK_NULL_VERSION("SteamInternal_FindOrCreateUserInterface rejects malformed", SteamInternal_FindOrCreateUserInterface(user, "SteamUser023-extra"));
    CHECK_NULL_VERSION("SteamInternal_FindOrCreateGameServerInterface rejects malformed", SteamInternal_FindOrCreateGameServerInterface(user, "SteamGameServer014-extra"));
    CHECK_NULL_VERSION("GetISteamUnifiedMessages rejects null", client->GetISteamUnifiedMessages(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamTimeline rejects null/unsupported", client->GetISteamTimeline(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamMasterServerUpdater rejects null", client->GetISteamMasterServerUpdater(user, pipe, NULL));
    CHECK_NULL_VERSION("GetISteamContentServer rejects null/unsupported", client->GetISteamContentServer(user, pipe, NULL));
#undef CHECK_NULL_VERSION

    /* Unknown and malformed versions are rejected by every direct getter. */
#define CHECK_REJECTED_VERSION(label, expression) check(label, (expression) == NULL)
    CHECK_REJECTED_VERSION("GetISteamUser rejects unknown version", client->GetISteamUser(user, pipe, "SteamUser999"));
    CHECK_REJECTED_VERSION("GetISteamUser rejects malformed version", client->GetISteamUser(user, pipe, "SteamUser022-extra"));
    CHECK_REJECTED_VERSION("GetISteamGameServer rejects unknown version", client->GetISteamGameServer(user, pipe, "SteamGameServer999"));
    CHECK_REJECTED_VERSION("GetISteamGameServer rejects malformed version", client->GetISteamGameServer(user, pipe, "SteamGameServer014-extra"));
    CHECK_REJECTED_VERSION("GetISteamFriends rejects unknown version", client->GetISteamFriends(user, pipe, "SteamFriends999"));
    CHECK_REJECTED_VERSION("GetISteamFriends rejects malformed version", client->GetISteamFriends(user, pipe, "SteamFriends016-extra"));
    CHECK_REJECTED_VERSION("GetISteamUtils rejects unknown version", client->GetISteamUtils(pipe, "SteamUtils999"));
    CHECK_REJECTED_VERSION("GetISteamUtils rejects malformed version", client->GetISteamUtils(pipe, "SteamUtils009-extra"));
    CHECK_REJECTED_VERSION("GetISteamMatchmaking rejects unknown version", client->GetISteamMatchmaking(user, pipe, "SteamMatchMaking999"));
    CHECK_REJECTED_VERSION("GetISteamMatchmaking rejects malformed version", client->GetISteamMatchmaking(user, pipe, "SteamMatchMaking008-extra"));
    CHECK_REJECTED_VERSION("GetISteamMatchmakingServers rejects unknown version", client->GetISteamMatchmakingServers(user, pipe, "SteamMatchMakingServers999"));
    CHECK_REJECTED_VERSION("GetISteamMatchmakingServers rejects malformed version", client->GetISteamMatchmakingServers(user, pipe, "SteamMatchMakingServers001-extra"));
    CHECK_REJECTED_VERSION("GetISteamGenericInterface rejects unknown version", client->GetISteamGenericInterface(user, pipe, "UnknownInterface999"));
    CHECK_REJECTED_VERSION("GetISteamGenericInterface rejects malformed version", client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets010-extra"));
    CHECK_REJECTED_VERSION("GetISteamUserStats rejects unknown version", client->GetISteamUserStats(user, pipe, "STEAMUSERSTATS_INTERFACE_VERSION999"));
    CHECK_REJECTED_VERSION("GetISteamUserStats rejects malformed version", client->GetISteamUserStats(user, pipe, "STEAMUSERSTATS_INTERFACE_VERSION013-extra"));
    CHECK_REJECTED_VERSION("GetISteamGameServerStats rejects unknown version", client->GetISteamGameServerStats(user, pipe, "SteamGameServerStats999"));
    CHECK_REJECTED_VERSION("GetISteamGameServerStats rejects malformed version", client->GetISteamGameServerStats(user, pipe, "SteamGameServerStats001-extra"));
    CHECK_REJECTED_VERSION("GetISteamApps rejects unknown version", client->GetISteamApps(user, pipe, "STEAMAPPS_INTERFACE_VERSION999"));
    CHECK_REJECTED_VERSION("GetISteamApps rejects malformed version", client->GetISteamApps(user, pipe, "STEAMAPPS_INTERFACE_VERSION008-extra"));
    CHECK_REJECTED_VERSION("GetISteamNetworking rejects unknown version", client->GetISteamNetworking(user, pipe, "SteamNetworking999"));
    CHECK_REJECTED_VERSION("GetISteamNetworking rejects malformed version", client->GetISteamNetworking(user, pipe, "SteamNetworking005-extra"));
    CHECK_REJECTED_VERSION("GetISteamRemoteStorage rejects unknown version", client->GetISteamRemoteStorage(user, pipe, "STEAMREMOTESTORAGE_INTERFACE_VERSION999"));
    CHECK_REJECTED_VERSION("GetISteamRemoteStorage rejects malformed version", client->GetISteamRemoteStorage(user, pipe, "STEAMREMOTESTORAGE_INTERFACE_VERSION015-extra"));
    CHECK_REJECTED_VERSION("GetISteamScreenshots rejects unknown version", client->GetISteamScreenshots(user, pipe, "STEAMSCREENSHOTS_INTERFACE_VERSION999"));
    CHECK_REJECTED_VERSION("GetISteamScreenshots rejects malformed version", client->GetISteamScreenshots(user, pipe, "STEAMSCREENSHOTS_INTERFACE_VERSION001-extra"));
    CHECK_REJECTED_VERSION("GetISteamGameSearch rejects unknown version", client->GetISteamGameSearch(user, pipe, "SteamMatchGameSearch999"));
    CHECK_REJECTED_VERSION("GetISteamGameSearch rejects malformed version", client->GetISteamGameSearch(user, pipe, "SteamMatchGameSearch001-extra"));
    CHECK_REJECTED_VERSION("GetISteamHTTP rejects unknown version", client->GetISteamHTTP(user, pipe, "STEAMHTTP_INTERFACE_VERSION999"));
    CHECK_REJECTED_VERSION("GetISteamHTTP rejects malformed version", client->GetISteamHTTP(user, pipe, "STEAMHTTP_INTERFACE_VERSION002-extra"));
    CHECK_REJECTED_VERSION("GetISteamController rejects unknown version", client->GetISteamController(user, pipe, "SteamController999"));
    CHECK_REJECTED_VERSION("GetISteamController rejects malformed version", client->GetISteamController(user, pipe, "SteamController007-extra"));
    CHECK_REJECTED_VERSION("GetISteamUGC rejects unknown version", client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION999"));
    CHECK_REJECTED_VERSION("GetISteamUGC rejects malformed version", client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION021-extra"));
    CHECK_REJECTED_VERSION("GetISteamAppList rejects unknown version", client->GetISteamAppList(user, pipe, "SteamAppList999"));
    CHECK_REJECTED_VERSION("GetISteamAppList rejects malformed version", client->GetISteamAppList(user, pipe, "SteamAppList001-extra"));
    CHECK_REJECTED_VERSION("GetISteamMusic rejects unknown version", client->GetISteamMusic(user, pipe, "STEAMMUSIC_INTERFACE_VERSION999"));
    CHECK_REJECTED_VERSION("GetISteamMusic rejects malformed version", client->GetISteamMusic(user, pipe, "STEAMMUSIC_INTERFACE_VERSION001-extra"));
    CHECK_REJECTED_VERSION("GetISteamMusicRemote rejects unknown version", client->GetISteamMusicRemote(user, pipe, "STEAMMUSICREMOTE_INTERFACE_VERSION999"));
    CHECK_REJECTED_VERSION("GetISteamMusicRemote rejects malformed version", client->GetISteamMusicRemote(user, pipe, "STEAMMUSICREMOTE_INTERFACE_VERSION001-extra"));
    CHECK_REJECTED_VERSION("GetISteamHTMLSurface rejects unknown version", client->GetISteamHTMLSurface(user, pipe, "STEAMHTMLSURFACE_INTERFACE_VERSION999"));
    CHECK_REJECTED_VERSION("GetISteamHTMLSurface rejects malformed version", client->GetISteamHTMLSurface(user, pipe, "STEAMHTMLSURFACE_INTERFACE_VERSION004-extra"));
    CHECK_REJECTED_VERSION("GetISteamInventory rejects unknown version", client->GetISteamInventory(user, pipe, "STEAMINVENTORY_INTERFACE_V999"));
    CHECK_REJECTED_VERSION("GetISteamInventory rejects malformed version", client->GetISteamInventory(user, pipe, "STEAMINVENTORY_INTERFACE_V002-extra"));
    CHECK_REJECTED_VERSION("GetISteamVideo rejects unknown version", client->GetISteamVideo(user, pipe, "STEAMVIDEO_INTERFACE_V999"));
    CHECK_REJECTED_VERSION("GetISteamVideo rejects malformed version", client->GetISteamVideo(user, pipe, "STEAMVIDEO_INTERFACE_V007-extra"));
    CHECK_REJECTED_VERSION("GetISteamParentalSettings rejects unknown version", client->GetISteamParentalSettings(user, pipe, "SteamParentalSettings999"));
    CHECK_REJECTED_VERSION("GetISteamParentalSettings rejects malformed version", client->GetISteamParentalSettings(user, pipe, "SteamParentalSettings001-extra"));
    CHECK_REJECTED_VERSION("GetISteamInput rejects unknown version", client->GetISteamInput(user, pipe, "SteamInput999"));
    CHECK_REJECTED_VERSION("GetISteamInput rejects malformed version", client->GetISteamInput(user, pipe, "SteamInput005-extra"));
    CHECK_REJECTED_VERSION("GetISteamParties rejects unknown version", client->GetISteamParties(user, pipe, "SteamParties999"));
    CHECK_REJECTED_VERSION("GetISteamParties rejects malformed version", client->GetISteamParties(user, pipe, "SteamParties002-extra"));
    CHECK_REJECTED_VERSION("GetISteamRemotePlay rejects unknown version", client->GetISteamRemotePlay(user, pipe, "STEAMREMOTEPLAY_INTERFACE_VERSION999"));
    CHECK_REJECTED_VERSION("GetISteamRemotePlay rejects malformed version", client->GetISteamRemotePlay(user, pipe, "STEAMREMOTEPLAY_INTERFACE_VERSION002-extra"));
    CHECK_REJECTED_VERSION("SteamGameServerInternal_CreateInterface rejects null", SteamGameServerInternal_CreateInterface(NULL));
    CHECK_REJECTED_VERSION("SteamGameServerInternal_CreateInterface rejects unknown", SteamGameServerInternal_CreateInterface("SteamGameServer999"));
    CHECK_REJECTED_VERSION("SteamGameServerInternal_CreateInterface rejects malformed", SteamGameServerInternal_CreateInterface("SteamGameServer014-extra"));
#undef CHECK_REJECTED_VERSION

    /* Empty version strings must never be treated as a default/current version. */
#define CHECK_EMPTY_VERSION(label, expression) check(label, (expression) == NULL)
    CHECK_EMPTY_VERSION("GetISteamUser rejects empty version", client->GetISteamUser(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamGameServer rejects empty version", client->GetISteamGameServer(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamFriends rejects empty version", client->GetISteamFriends(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamUtils rejects empty version", client->GetISteamUtils(pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamMatchmaking rejects empty version", client->GetISteamMatchmaking(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamMatchmakingServers rejects empty version", client->GetISteamMatchmakingServers(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamGenericInterface rejects empty version", client->GetISteamGenericInterface(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamUserStats rejects empty version", client->GetISteamUserStats(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamGameServerStats rejects empty version", client->GetISteamGameServerStats(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamApps rejects empty version", client->GetISteamApps(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamNetworking rejects empty version", client->GetISteamNetworking(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamRemoteStorage rejects empty version", client->GetISteamRemoteStorage(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamScreenshots rejects empty version", client->GetISteamScreenshots(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamGameSearch rejects empty version", client->GetISteamGameSearch(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamHTTP rejects empty version", client->GetISteamHTTP(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamController rejects empty version", client->GetISteamController(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamUGC rejects empty version", client->GetISteamUGC(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamAppList rejects empty version", client->GetISteamAppList(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamMusic rejects empty version", client->GetISteamMusic(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamMusicRemote rejects empty version", client->GetISteamMusicRemote(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamHTMLSurface rejects empty version", client->GetISteamHTMLSurface(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamInventory rejects empty version", client->GetISteamInventory(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamVideo rejects empty version", client->GetISteamVideo(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamParentalSettings rejects empty version", client->GetISteamParentalSettings(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamInput rejects empty version", client->GetISteamInput(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamParties rejects empty version", client->GetISteamParties(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamRemotePlay rejects empty version", client->GetISteamRemotePlay(user, pipe, ""));
    CHECK_EMPTY_VERSION("SteamInternal_CreateInterface rejects empty version", SteamInternal_CreateInterface(""));
    CHECK_EMPTY_VERSION("SteamInternal_FindOrCreateUserInterface rejects empty version", SteamInternal_FindOrCreateUserInterface(user, ""));
    CHECK_EMPTY_VERSION("SteamInternal_FindOrCreateGameServerInterface rejects empty version", SteamInternal_FindOrCreateGameServerInterface(user, ""));
    CHECK_EMPTY_VERSION("GetISteamUnifiedMessages rejects empty version", client->GetISteamUnifiedMessages(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamTimeline rejects empty version", client->GetISteamTimeline(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamMasterServerUpdater rejects empty version", client->GetISteamMasterServerUpdater(user, pipe, ""));
    CHECK_EMPTY_VERSION("GetISteamContentServer rejects empty version", client->GetISteamContentServer(user, pipe, ""));
    CHECK_EMPTY_VERSION("SteamGameServerInternal_CreateInterface rejects empty version", SteamGameServerInternal_CreateInterface(""));
#undef CHECK_EMPTY_VERSION

    /* Direct factories must not accept a family prefix plus an unknown suffix. */
    check("GetISteamUser rejects malformed suffix",
          client->GetISteamUser(user, pipe, "SteamUser023-extra") == NULL);
    check("GetISteamFriends rejects malformed suffix",
          client->GetISteamFriends(user, pipe, "SteamFriends018-extra") == NULL);
    check("GetISteamMatchmaking rejects malformed suffix",
          client->GetISteamMatchmaking(user, pipe, "SteamMatchMaking008-extra") == NULL);
    check("GetISteamApps rejects malformed suffix",
          client->GetISteamApps(user, pipe, "STEAMAPPS_INTERFACE_VERSION008-extra") == NULL);
    check("GetISteamUGC rejects malformed suffix",
          client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION021-extra") == NULL);
    check("GetISteamGenericInterface rejects malformed socket suffix",
          client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets013-extra") == NULL);

    check("GetISteamUnifiedMessages rejects unknown version",
          client->GetISteamUnifiedMessages(user, pipe, "STEAMUNIFIEDMESSAGES_INTERFACE_VERSION999") == NULL);
    check("GetISteamUnifiedMessages rejects malformed version",
          client->GetISteamUnifiedMessages(user, pipe, "STEAMUNIFIEDMESSAGES_INTERFACE_VERSION-extra") == NULL);
    check("GetISteamTimeline rejects unknown version",
          client->GetISteamTimeline(user, pipe, "STEAMTIMELINE_INTERFACE_V999") == NULL);
    check("GetISteamTimeline rejects malformed version",
          client->GetISteamTimeline(user, pipe, "STEAMTIMELINE_INTERFACE_V004-extra") == NULL);
    check("GetISteamTimeline remains explicitly unsupported",
          client->GetISteamTimeline(user, pipe, "STEAMTIMELINE_INTERFACE_V004") == NULL);
    check("GetISteamMasterServerUpdater rejects unknown version",
          client->GetISteamMasterServerUpdater(user, pipe, "STEAMMASTERSERVERUPDATER_INTERFACE_VERSION999") == NULL);
    check("GetISteamMasterServerUpdater rejects malformed version",
          client->GetISteamMasterServerUpdater(user, pipe, "STEAMMASTERSERVERUPDATER_INTERFACE_VERSION-extra") == NULL);
    check("GetISteamContentServer remains explicitly unsupported",
          client->GetISteamContentServer(user, pipe, "SteamContentServer001") == NULL);
    check("GetISteamContentServer rejects unknown version",
          client->GetISteamContentServer(user, pipe, "SteamContentServer999") == NULL);
    check("GetISteamContentServer rejects malformed version",
          client->GetISteamContentServer(user, pipe, "SteamContentServer001-extra") == NULL);
    check("SteamInternal_FindOrCreateUserInterface rejects unknown version",
          SteamInternal_FindOrCreateUserInterface(user, "SteamUser999") == NULL);
    check("SteamInternal_FindOrCreateGameServerInterface rejects unknown version",
          SteamInternal_FindOrCreateGameServerInterface(user, "SteamGameServer999") == NULL);
    check("GetISteamMasterServerUpdater remains explicitly unsupported",
          client->GetISteamMasterServerUpdater(user, pipe, "STEAMMASTERSERVERUPDATER_INTERFACE_VERSION001") == NULL);

    client->BReleaseSteamPipe(pipe);
    SteamAPI_Shutdown();

    if (failures) {
        printf("FAIL: %d check(s) failed\n", failures);
        return 1;
    }
    printf("PASS: all legacy dispatch checks passed\n");
    return 0;
}
