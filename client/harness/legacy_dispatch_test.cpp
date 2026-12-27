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

    client->BReleaseSteamPipe(pipe);
    SteamAPI_Shutdown();

    if (failures) {
        printf("FAIL: %d check(s) failed\n", failures);
        return 1;
    }
    printf("PASS: all legacy dispatch checks passed\n");
    return 0;
}
