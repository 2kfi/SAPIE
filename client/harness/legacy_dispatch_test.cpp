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
#include <initializer_list>
#include <vector>

/* Exported by the client DLL but omitted from this SDK header set. */
S_API void *S_CALLTYPE SteamGameServerInternal_CreateInterface(const char *ver);

static int failures = 0;

static void check(const char *name, bool ok)
{
    printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) ++failures;
}

template <typename Range, typename Lookup>
static void check_supported_version_range(const char *factory, const Range &versions, Lookup lookup,
                                          std::vector<const char *> *generic_versions)
{
    unsigned int checked = 0;
    unsigned int passed = 0;
    for (const char *version : versions) {
        ++checked;
        if (lookup(version) != NULL) {
            ++passed;
        } else {
            printf("FAIL: %s rejected exact advertised version %s\n", factory, version);
            ++failures;
        }
        if (generic_versions) generic_versions->push_back(version);
    }
    printf("%s: %s (%u/%u exact advertised routes accepted)\n",
           passed == checked ? "PASS" : "FAIL", factory, passed, checked);
}

template <typename Lookup>
static void check_supported_versions(const char *factory, std::initializer_list<const char *> versions, Lookup lookup,
                                     std::vector<const char *> *generic_versions = NULL)
{
    check_supported_version_range(factory, versions, lookup, generic_versions);
}

template <typename Lookup>
static void check_supported_versions(const char *factory, const std::vector<const char *> &versions, Lookup lookup,
                                     std::vector<const char *> *generic_versions = NULL)
{
    check_supported_version_range(factory, versions, lookup, generic_versions);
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

    /* Positive exact-version acceptance matrix. These checks establish only
     * that each source-advertised route is reachable and returns a pointer;
     * Gate A separately establishes whether that pointer has the correct ABI. */
    std::vector<const char *> generic_direct_versions;
    // Server-pipe-only interfaces: included in the source ABI matrix, but not
    // requested on the client pipe in this harness.
    const char *abi_server_pipe_only_versions[] = {
        "STEAMGAMESERVERITEMS_INTERFACE_VERSION001",
        "STEAMGAMESERVERITEMS_INTERFACE_VERSION002",
        "STEAMGAMESERVERITEMS_INTERFACE_VERSION003",
        "STEAMGAMESERVERITEMS_INTERFACE_VERSION004"
    };
    (void)abi_server_pipe_only_versions;

    check_supported_versions("GetISteamUser", {
        "SteamUser001",
        "SteamUser008",
        "SteamUser009",
        "SteamUser010",
        "SteamUser011",
        "SteamUser012",
        "SteamUser013",
        "SteamUser014",
        "SteamUser015",
        "SteamUser016",
        "SteamUser017",
        "SteamUser018",
        "SteamUser019",
        "SteamUser020",
        "SteamUser021",
        "SteamUser022",
        "SteamUser023"
    }, [&](const char *version) { return client->GetISteamUser(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamGameServer", {
        "SteamGameServer001",
        "SteamGameServer002",
        "SteamGameServer003",
        "SteamGameServer004",
        "SteamGameServer012",
        "SteamGameServer013",
        "SteamGameServer015"
    }, [&](const char *version) { return client->GetISteamGameServer(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamFriends", {
        "SteamFriends001",
        "SteamFriends002",
        "SteamFriends003",
        "SteamFriends004",
        "SteamFriends005",
        "SteamFriends006",
        "SteamFriends007",
        "SteamFriends008",
        "SteamFriends009",
        "SteamFriends010",
        "SteamFriends011",
        "SteamFriends012",
        "SteamFriends013",
        "SteamFriends014",
        "SteamFriends015",
        "SteamFriends016",
        "SteamFriends017",
        "SteamFriends018"
    }, [&](const char *version) { return client->GetISteamFriends(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamUtils", {
        "SteamUtils004",
        "SteamUtils008",
        "SteamUtils009"
    }, [&](const char *version) { return client->GetISteamUtils(pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamMatchmaking", {
        "SteamMatchMaking002",
        "SteamMatchMaking003",
        "SteamMatchMaking004",
        "SteamMatchMaking005",
        "SteamMatchMaking006",
        "SteamMatchMaking007",
        "SteamMatchMaking008",
        "SteamMatchMaking009"
    }, [&](const char *version) { return client->GetISteamMatchmaking(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamMatchmakingServers", {
        "SteamMatchMakingServers002"
    }, [&](const char *version) { return client->GetISteamMatchmakingServers(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamUserStats", {
        "STEAMUSERSTATS_INTERFACE_VERSION013"
    }, [&](const char *version) { return client->GetISteamUserStats(user, pipe, version); }, &generic_direct_versions);
    // UserStats v001-v012 reverse the overloaded GetStat/SetStat slots
    // relative to the vendored SDK declarations; only v013 is retained.
    for (int version = 1; version <= 12; ++version) {
        char interface_version[64];
        char direct_label[128];
        char generic_label[128];
        std::snprintf(interface_version, sizeof(interface_version),
                      "STEAMUSERSTATS_INTERFACE_VERSION%03d", version);
        std::snprintf(direct_label, sizeof(direct_label),
                      "UserStats version %03d rejected directly", version);
        std::snprintf(generic_label, sizeof(generic_label),
                      "UserStats version %03d rejected through generic factory", version);
        check(direct_label,
              client->GetISteamUserStats(user, pipe, interface_version) == NULL);
        check(generic_label,
              client->GetISteamGenericInterface(user, pipe, interface_version) == NULL);
    }
    check_supported_versions("GetISteamApps", {
        "STEAMAPPS_INTERFACE_VERSION001",
        "STEAMAPPS_INTERFACE_VERSION003"
    }, [&](const char *version) { return client->GetISteamApps(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamNetworking", {
        "SteamNetworking001",
        "SteamNetworking002",
        "SteamNetworking003",
        "SteamNetworking004",
        "SteamNetworking005",
        "SteamNetworking006"
    }, [&](const char *version) { return client->GetISteamNetworking(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamRemoteStorage", {
        "STEAMREMOTESTORAGE_INTERFACE_VERSION001",
        "STEAMREMOTESTORAGE_INTERFACE_VERSION002",
        "STEAMREMOTESTORAGE_INTERFACE_VERSION003",
        "STEAMREMOTESTORAGE_INTERFACE_VERSION004",
        "STEAMREMOTESTORAGE_INTERFACE_VERSION005",
        "STEAMREMOTESTORAGE_INTERFACE_VERSION006",
        "STEAMREMOTESTORAGE_INTERFACE_VERSION007",
        "STEAMREMOTESTORAGE_INTERFACE_VERSION008",
        "STEAMREMOTESTORAGE_INTERFACE_VERSION009",
        "STEAMREMOTESTORAGE_INTERFACE_VERSION010",
        "STEAMREMOTESTORAGE_INTERFACE_VERSION011",
        "STEAMREMOTESTORAGE_INTERFACE_VERSION012",
        "STEAMREMOTESTORAGE_INTERFACE_VERSION013",
        "STEAMREMOTESTORAGE_INTERFACE_VERSION014",
        "STEAMREMOTESTORAGE_INTERFACE_VERSION016"
    }, [&](const char *version) { return client->GetISteamRemoteStorage(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamScreenshots", {
        "STEAMSCREENSHOTS_INTERFACE_VERSION003"
    }, [&](const char *version) { return client->GetISteamScreenshots(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamHTTP", {
        "STEAMHTTP_INTERFACE_VERSION001",
        "STEAMHTTP_INTERFACE_VERSION002",
        "STEAMHTTP_INTERFACE_VERSION003"
    }, [&](const char *version) { return client->GetISteamHTTP(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamController", {
        "SteamController003",
        "SteamController004",
        "SteamController005",
        "SteamController006",
        "SteamController007",
        "SteamController008"
    }, [&](const char *version) { return client->GetISteamController(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamUGC", {
        "STEAMUGC_INTERFACE_VERSION001",
        "STEAMUGC_INTERFACE_VERSION002",
        "STEAMUGC_INTERFACE_VERSION003",
        "STEAMUGC_INTERFACE_VERSION004",
        "STEAMUGC_INTERFACE_VERSION005",
        "STEAMUGC_INTERFACE_VERSION006",
        "STEAMUGC_INTERFACE_VERSION007",
        "STEAMUGC_INTERFACE_VERSION008",
        "STEAMUGC_INTERFACE_VERSION009",
        "STEAMUGC_INTERFACE_VERSION010",
        "STEAMUGC_INTERFACE_VERSION011",
        "STEAMUGC_INTERFACE_VERSION018",
        "STEAMUGC_INTERFACE_VERSION019",
        "STEAMUGC_INTERFACE_VERSION020",
        "STEAMUGC_INTERFACE_VERSION021"
    }, [&](const char *version) { return client->GetISteamUGC(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamHTMLSurface", {
        "STEAMHTMLSURFACE_INTERFACE_VERSION_001",
        "STEAMHTMLSURFACE_INTERFACE_VERSION_002",
        "STEAMHTMLSURFACE_INTERFACE_VERSION_003",
        "STEAMHTMLSURFACE_INTERFACE_VERSION_004",
        "STEAMHTMLSURFACE_INTERFACE_VERSION_005"
    }, [&](const char *version) { return client->GetISteamHTMLSurface(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamInventory", {
        "STEAMINVENTORY_INTERFACE_V001",
        "STEAMINVENTORY_INTERFACE_V001"
    }, [&](const char *version) { return client->GetISteamInventory(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamVideo", {
        "STEAMVIDEO_INTERFACE_V002"
    }, [&](const char *version) { return client->GetISteamVideo(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamInput", {
        "SteamInput001",
        "SteamInput002",
        "SteamInput005",
        "SteamInput006"
    }, [&](const char *version) { return client->GetISteamInput(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamRemotePlay", {
        "STEAMREMOTEPLAY_INTERFACE_VERSION002"
    }, [&](const char *version) { return client->GetISteamRemotePlay(user, pipe, version); }, &generic_direct_versions);
    // The only GameServerStats declaration reverses float/int overloads.
    check("SteamGameServerStats001 rejected due GetUserStat/SetUserStat slot-order mismatch",
          client->GetISteamGameServerStats(user, pipe, "SteamGameServerStats001") == NULL);
    check("generic SteamGameServerStats001 rejected",
          client->GetISteamGenericInterface(user, pipe, "SteamGameServerStats001") == NULL);
    check_supported_versions("GetISteamGameSearch", {
        "SteamMatchGameSearch001"
    }, [&](const char *version) { return client->GetISteamGameSearch(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamParties", {
        "SteamParties002"
    }, [&](const char *version) { return client->GetISteamParties(user, pipe, version); }, &generic_direct_versions);
    check_supported_versions("GetISteamGenericInterface (direct-family routes)", generic_direct_versions,
        [&](const char *version) { return client->GetISteamGenericInterface(user, pipe, version); });
    /* SteamGameServerItems001-004 are server-pipe-only and deliberately
     * return NULL through this client pipe; they are not client-positive routes. */
    check_supported_versions("GetISteamGenericInterface (generic-only routes)", {
        "SteamAppDisableUpdate001",
        "STEAMAPPTICKET_INTERFACE_VERSION001",
        "SteamGameStats001",
        "SteamMasterServerUpdater001",
        "STEAMUNIFIEDMESSAGES_INTERFACE_VERSION001",
        "SteamNetworkingSockets001",
        "SteamNetworkingSockets010",
        "SteamNetworkingSockets013",
        "SteamNetworkingMessages002",
        "SteamGameCoordinator001",
        "STEAMTV_INTERFACE_V001",
        "STEAMUSERITEMS_INTERFACE_VERSION001",
        "STEAMUSERITEMS_INTERFACE_VERSION002",
        "STEAMUSERITEMS_INTERFACE_VERSION003",
        "STEAMUSERITEMS_INTERFACE_VERSION004",
        "SteamNetworkingUtils001",
        "SteamNetworkingUtils002",
        "SteamNetworkingUtils003",
        "SteamNetworkingUtils004"
    }, [&](const char *version) { return client->GetISteamGenericInterface(user, pipe, version); });


    check_supported_versions("SteamInternal_CreateInterface", {
        "SteamClient001", "SteamClient002", "SteamClient003", "SteamClient004",
        "SteamClient005", "SteamClient006", "SteamClient008",
        "SteamClient009", "SteamClient010", "SteamClient011", "SteamClient012",
        "SteamClient013", "SteamClient014", "SteamClient015", "SteamClient016",
        "SteamClient017", "SteamClient018", "SteamClient019", "SteamClient020",
        "SteamClient021", "SteamClient022", "SteamClient023"
    }, [&](const char *version) { return SteamInternal_CreateInterface(version); });
    check_supported_versions("SteamGameServerInternal_CreateInterface", {
        "SteamClient001", "SteamClient002", "SteamClient003", "SteamClient004",
        "SteamClient005", "SteamClient006", "SteamClient008",
        "SteamClient009", "SteamClient010", "SteamClient011", "SteamClient012",
        "SteamClient013", "SteamClient014", "SteamClient015", "SteamClient016",
        "SteamClient017", "SteamClient018", "SteamClient019", "SteamClient020",
        "SteamClient021", "SteamClient022", "SteamClient023"
    }, [&](const char *version) { return SteamGameServerInternal_CreateInterface(version); });
    check_supported_versions("SteamInternal_FindOrCreateUserInterface", generic_direct_versions,
        [&](const char *version) { return SteamInternal_FindOrCreateUserInterface(user, version); });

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
    // These declarations disagree with their SDK headers: 002 (11/14),
    // 003 (17/18), 005 (23/27), 006 (25/29), 007 (27/26), 010 (39/38).
    for (int version : {2, 3, 5, 6, 7, 10}) {
        char interface_version[64];
        char direct_label[128];
        char generic_label[128];
        std::snprintf(interface_version, sizeof(interface_version),
                      "SteamUtils%03d", version);
        std::snprintf(direct_label, sizeof(direct_label),
                      "SteamUtils version %03d rejected directly", version);
        std::snprintf(generic_label, sizeof(generic_label),
                      "SteamUtils version %03d rejected through generic factory", version);
        check(direct_label, client->GetISteamUtils(pipe, interface_version) == NULL);
        check(generic_label, client->GetISteamGenericInterface(user, pipe, interface_version) == NULL);
    }
    check("generic SteamUtils001 returns NULL",
          client->GetISteamGenericInterface(user, pipe, "SteamUtils001") == NULL);
    check("SteamInput007 returns NULL (no verified historical layout)",
          client->GetISteamInput(user, pipe, "SteamInput007") == NULL);
    check("SteamNetworkingSockets002 rejected due to 28/29 method-count mismatch",
          client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets002") == NULL);
    check("SteamNetworkingSockets003 rejected due to 29/33 method-count mismatch",
          client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets003") == NULL);
    check("SteamNetworkingSockets004 rejected due to 31/33 method-count mismatch",
          client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets004") == NULL);
    check("SteamNetworkingSockets006 rejected due to 34/36 method-count mismatch",
          client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets006") == NULL);
    check("SteamNetworkingSockets008 rejected due to 39/44 method-count mismatch",
          client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets008") == NULL);
    check("SteamNetworkingSockets009 rejected due to 41/40 method-count mismatch",
          client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets009") == NULL);
    check("SteamNetworkingSockets012 rejected due to 47/46 method-count mismatch",
          client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets012") == NULL);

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
    CHECK_REJECTED_VERSION("SteamGameServerInternal_CreateInterface rejects unknown", SteamGameServerInternal_CreateInterface("SteamClient999"));
    CHECK_REJECTED_VERSION("SteamGameServerInternal_CreateInterface rejects malformed", SteamGameServerInternal_CreateInterface("SteamClient020-extra"));
    check("SteamGameServerInternal_CreateInterface preserves exact SteamClient020 route",
          SteamGameServerInternal_CreateInterface("SteamClient020") != NULL);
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

    check("SteamInternal_FindOrCreateUserInterface rejects unknown version",
          SteamInternal_FindOrCreateUserInterface(user, "SteamUser999") == NULL);
    check("SteamInternal_FindOrCreateGameServerInterface rejects unknown version",
          SteamInternal_FindOrCreateGameServerInterface(user, "SteamGameServer999") == NULL);
    // Historical GameServer specs with method-count mismatches are rejected.
    for (int version : {5, 8, 9, 10, 11, 14}) {
        char interface_version[64];
        char direct_label[128];
        char generic_label[128];
        std::snprintf(interface_version, sizeof(interface_version),
                      "SteamGameServer%03d", version);
        std::snprintf(direct_label, sizeof(direct_label),
                      "GameServer version %03d rejected directly", version);
        std::snprintf(generic_label, sizeof(generic_label),
                      "GameServer version %03d rejected through generic factory", version);
        check(direct_label,
              client->GetISteamGameServer(user, pipe, interface_version) == NULL);
        check(generic_label,
              client->GetISteamGenericInterface(user, pipe, interface_version) == NULL);
    }
    check("generic SteamGameServer005 rejected",
          client->GetISteamGenericInterface(user, pipe, "SteamGameServer005") == NULL);
    check("SteamInternal_CreateInterface rejects SteamClient007 (22/21 method mismatch)",
          SteamInternal_CreateInterface("SteamClient007") == NULL);
    check("SteamGameServerInternal_CreateInterface rejects SteamClient007 (22/21 method mismatch)",
          SteamGameServerInternal_CreateInterface("SteamClient007") == NULL);

    check("SteamMatchMakingServers001 returns NULL (no authoritative historical header)",
          client->GetISteamMatchmakingServers(user, pipe, "SteamMatchMakingServers001") == NULL);
    check("generic SteamMatchMakingServers001 returns NULL",
          client->GetISteamGenericInterface(user, pipe, "SteamMatchMakingServers001") == NULL);
    check("STEAMREMOTESTORAGE_INTERFACE_VERSION015 returns NULL (no v015 header)",
          client->GetISteamRemoteStorage(user, pipe, "STEAMREMOTESTORAGE_INTERFACE_VERSION015") == NULL);
    check("generic RemoteStorage015 returns NULL",
          client->GetISteamGenericInterface(user, pipe, "STEAMREMOTESTORAGE_INTERFACE_VERSION015") == NULL);
    check("STEAMSCREENSHOTS_INTERFACE_VERSION001 returns NULL (no v001 header)",
          client->GetISteamScreenshots(user, pipe, "STEAMSCREENSHOTS_INTERFACE_VERSION001") == NULL);
    check("generic Screenshots001 returns NULL",
          client->GetISteamGenericInterface(user, pipe, "STEAMSCREENSHOTS_INTERFACE_VERSION001") == NULL);
    check("STEAMVIDEO_INTERFACE_V007 returns NULL (no v007 header)",
          client->GetISteamVideo(user, pipe, "STEAMVIDEO_INTERFACE_V007") == NULL);
    check("generic VideoV007 returns NULL",
          client->GetISteamGenericInterface(user, pipe, "STEAMVIDEO_INTERFACE_V007") == NULL);
    check("STEAMUGC_INTERFACE_VERSION placeholder returns NULL",
          client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION") == NULL);
    check("generic STEAMUGC_INTERFACE_VERSION placeholder returns NULL",
          client->GetISteamGenericInterface(user, pipe, "STEAMUGC_INTERFACE_VERSION") == NULL);

    // These interface IDs previously returned SAPIE implementation objects
    // without a matching versioned Steamworks SDK vtable declaration.
    check("STEAMUGC_INTERFACE_VERSION017 rejected: SDK method count mismatch",
          client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION017") == NULL);
    check("generic STEAMUGC_INTERFACE_VERSION017 rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMUGC_INTERFACE_VERSION017") == NULL);
    // UGC012's two CreateQueryAllUGCRequest overloads are reversed in the
    // SKYNET spec compared with the vendored SDK vtable declaration.
    check("STEAMUGC_INTERFACE_VERSION012 rejected due overload slot-order mismatch",
          client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION012") == NULL);
    check("generic STEAMUGC_INTERFACE_VERSION012 rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMUGC_INTERFACE_VERSION012") == NULL);
    // UGC013 reverses both overloaded method pairs (slots 1/2 and 13/14)
    // between the SKYNET spec and the vendored SDK vtable declaration.
    check("STEAMUGC_INTERFACE_VERSION013 rejected due overloaded slot-order mismatches",
          client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION013") == NULL);
    check("generic STEAMUGC_INTERFACE_VERSION013 rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMUGC_INTERFACE_VERSION013") == NULL);
    // UGC014-016 put the cursor/page CreateQueryAllUGCRequest overloads
    // in the reverse order from the vendored SDK headers.
    check("STEAMUGC_INTERFACE_VERSION014 rejected due cursor/page slot-order mismatch",
          client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION014") == NULL);
    check("generic STEAMUGC_INTERFACE_VERSION014 rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMUGC_INTERFACE_VERSION014") == NULL);
    check("STEAMUGC_INTERFACE_VERSION015 rejected due cursor/page slot-order mismatch",
          client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION015") == NULL);
    check("generic STEAMUGC_INTERFACE_VERSION015 rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMUGC_INTERFACE_VERSION015") == NULL);
    check("STEAMUGC_INTERFACE_VERSION016 rejected due cursor/page slot-order mismatch",
          client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION016") == NULL);
    check("generic STEAMUGC_INTERFACE_VERSION016 rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMUGC_INTERFACE_VERSION016") == NULL);
    // Apps v002 is not safe to expose: its spec has BIsDlcInstalled as an
    // eighth slot, but the vendored ISteamApps002 header declares only seven.
    check("STEAMAPPS_INTERFACE_VERSION002 rejected due 8/7 method mismatch",
          client->GetISteamApps(user, pipe, "STEAMAPPS_INTERFACE_VERSION002") == NULL);
    check("generic STEAMAPPS_INTERFACE_VERSION002 rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMAPPS_INTERFACE_VERSION002") == NULL);
    // Apps v004 has an extra SDK slot (RegisterActivationCode) missing from
    // the corresponding SKYNET spec, so it cannot be advertised as verified.
    check("STEAMAPPS_INTERFACE_VERSION004 rejected due 14/15 method mismatch",
          client->GetISteamApps(user, pipe, "STEAMAPPS_INTERFACE_VERSION004") == NULL);
    check("generic STEAMAPPS_INTERFACE_VERSION004 rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMAPPS_INTERFACE_VERSION004") == NULL);
    check("STEAMAPPS_INTERFACE_VERSION005 rejected due 20/21 method mismatch",
          client->GetISteamApps(user, pipe, "STEAMAPPS_INTERFACE_VERSION005") == NULL);
    check("generic STEAMAPPS_INTERFACE_VERSION005 rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMAPPS_INTERFACE_VERSION005") == NULL);
    check("STEAMAPPS_INTERFACE_VERSION006 rejected due slot signature mismatch",
          client->GetISteamApps(user, pipe, "STEAMAPPS_INTERFACE_VERSION006") == NULL);
    check("generic STEAMAPPS_INTERFACE_VERSION006 rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMAPPS_INTERFACE_VERSION006") == NULL);
    check("STEAMAPPS_INTERFACE_VERSION007 rejected due 25/24 method mismatch",
          client->GetISteamApps(user, pipe, "STEAMAPPS_INTERFACE_VERSION007") == NULL);
    check("generic STEAMAPPS_INTERFACE_VERSION007 rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMAPPS_INTERFACE_VERSION007") == NULL);
    check("STEAMAPPS_INTERFACE_VERSION008 rejected due 33/30 method mismatch",
          client->GetISteamApps(user, pipe, "STEAMAPPS_INTERFACE_VERSION008") == NULL);
    check("generic STEAMAPPS_INTERFACE_VERSION008 rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMAPPS_INTERFACE_VERSION008") == NULL);
    // Inventory v002 has four SetProperty overloads in a different vtable
    // order from the spec, despite matching names/signature sets.
    check("STEAMINVENTORY_INTERFACE_V003 rejected due SetProperty slot-order mismatch",
          client->GetISteamInventory(user, pipe, "STEAMINVENTORY_INTERFACE_V003") == NULL);
    check("generic STEAMINVENTORY_INTERFACE_V003 rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMINVENTORY_INTERFACE_V003") == NULL);
    check("STEAMINVENTORY_INTERFACE_V002 rejected due SetProperty slot-order mismatch",
          client->GetISteamInventory(user, pipe, "STEAMINVENTORY_INTERFACE_V002") == NULL);
    check("generic STEAMINVENTORY_INTERFACE_V002 rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMINVENTORY_INTERFACE_V002") == NULL);
    check("SteamNetworkingSocketsSerialized002 is rejected", client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSocketsSerialized002") == NULL);
    check("SteamNetworkingSocketsSerialized003 is rejected", client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSocketsSerialized003") == NULL);
    check("SteamNetworkingSocketsSerialized004 is rejected", client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSocketsSerialized004") == NULL);
    check("SteamNetworkingSocketsSerialized005 is rejected", client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSocketsSerialized005") == NULL);
    check("legacy STEAMCONTROLLER_INTERFACE_VERSION alias is rejected",
          client->GetISteamController(user, pipe, "STEAMCONTROLLER_INTERFACE_VERSION") == NULL);
    check("generic legacy STEAMCONTROLLER_INTERFACE_VERSION alias is rejected",
          client->GetISteamGenericInterface(user, pipe, "STEAMCONTROLLER_INTERFACE_VERSION") == NULL);

    client->BReleaseSteamPipe(pipe);
    SteamAPI_Shutdown();

    if (failures) {
        printf("FAIL: %d check(s) failed\n", failures);
        return 1;
    }
    printf("PASS: all legacy dispatch checks passed\n");
    return 0;
}
