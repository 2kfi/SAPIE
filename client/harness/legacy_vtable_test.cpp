/* Tier A raw-vtable runtime dispatch test.
 *
 * Requests historical Steam interface versions through ISteamClient and
 * checks only pointer/slot presence (no semantic calls):
 *   - supported versions return non-NULL with every vtable slot in
 *     [0, spec_count) non-NULL;
 *   - unsupported versions return NULL;
 *   - the accepted NetworkingSockets010 and 013 adapters expose distinct
 *     SendMessages implementations at slot 12 (3 arguments vs. 4).
 *
 * Slot counts are max-slot-index + 1 from tools/skynet/specs/*.txt
 * (those files may carry several leading '#' comment lines, so the
 * count is derived from the slot indices, not the line count):
 *   SteamNetworkingSockets010.txt                          46
 *   SteamNetworkingSockets013.txt                          47
 *   STEAMUGC_INTERFACE_VERSION011.txt                      75
 *   STEAMUGC_INTERFACE_VERSION018.txt                      90
 *   STEAMUGC_INTERFACE_VERSION019.txt                      91
 *   STEAMUGC_INTERFACE_VERSION020.txt                      94
 *   STEAMUGC_INTERFACE_VERSION021.txt                      99
 *   SteamUser001.txt                                       28
 *   SteamUser008.txt                                        7
 *   STEAMREMOTEPLAY_INTERFACE_VERSION002.txt                8
 *   SteamClient001.txt                                     13
 *   SteamClient021.txt                                     40
 *   SteamFriends001.txt                                    27
 *   SteamFriends018.txt                                    78
 *
 * The shared SDK header still advertises SteamNetworkingSockets012 as its
 * current macro, but that route is rejected because the SKYNET spec declares
 * 47 methods while the SDK header declares 46. UGC012–016 are deliberately
 * rejected because the SKYNET specs reverse overloaded method slots relative
 * to the vendored SDK declarations. UGC017 is also rejected: its SKYNET spec
 * has 90 methods while the vendored SDK class has 89.
 */

#include <steam_api.h>

#include <cstdio>

static int failures = 0;

static void **vtable_of(void *iface)
{
    return iface ? *reinterpret_cast<void ***>(iface) : NULL;
}

static void check_iface(const char *label, void *iface, int slot_count)
{
    if (!iface) {
        printf("FAIL: %s returned NULL\n", label);
        ++failures;
        return;
    }
    void **vtable = vtable_of(iface);
    if (!vtable) {
        printf("FAIL: %s has NULL vtable\n", label);
        ++failures;
        return;
    }
    for (int i = 0; i < slot_count; ++i) {
        if (!vtable[i]) {
            printf("FAIL: %s vtable slot %d is NULL (expected %d non-NULL slots)\n",
                   label, i, slot_count);
            ++failures;
            return;
        }
    }
    printf("PASS: %s non-NULL, all %d vtable slots non-NULL\n", label, slot_count);
}

static void check_null(const char *label, void *iface)
{
    if (iface) {
        printf("FAIL: %s expected NULL, got non-NULL\n", label);
        ++failures;
        return;
    }
    printf("PASS: %s returned NULL as expected\n", label);
}

static void check_slot_differs(const char *label, void *legacy, void *modern, int slot)
{
    if (!legacy || !modern) {
        printf("FAIL: %s cannot compare slot %d (legacy=%p modern=%p)\n",
               label, slot, legacy, modern);
        ++failures;
        return;
    }
    void **legacy_vtable = vtable_of(legacy);
    void **modern_vtable = vtable_of(modern);
    if (!legacy_vtable || !modern_vtable) {
        printf("FAIL: %s cannot compare slot %d (NULL vtable)\n", label, slot);
        ++failures;
        return;
    }
    if (legacy_vtable[slot] == modern_vtable[slot]) {
        printf("FAIL: %s slot %d matches modern (%p); legacy adapter not dispatched\n",
               label, slot, legacy_vtable[slot]);
        ++failures;
        return;
    }
    printf("PASS: %s slot %d differs from modern (legacy=%p modern=%p)\n",
           label, slot, legacy_vtable[slot], modern_vtable[slot]);
}

int main()
{
    if (!SteamAPI_Init()) {
        printf("FAIL: SteamAPI_Init returned false\n");
        return 2;
    }

    ISteamClient *client = SteamClient();
    if (!client) {
        printf("FAIL: SteamClient() returned NULL\n");
        SteamAPI_Shutdown();
        return 2;
    }

    HSteamPipe pipe = client->CreateSteamPipe();
    if (!pipe) {
        printf("FAIL: CreateSteamPipe returned 0\n");
        SteamAPI_Shutdown();
        return 2;
    }
    HSteamUser user = client->ConnectToGlobalUser(pipe);
    if (!user) {
        printf("FAIL: ConnectToGlobalUser returned 0\n");
        client->BReleaseSteamPipe(pipe);
        SteamAPI_Shutdown();
        return 2;
    }
    printf("INFO: pipe %d user %d\n", (int)pipe, (int)user);

    // 010 and 013 are both verified generic adapter routes. Current 012 is
    // rejected: the SKYNET spec declares 47 methods while the shared SDK
    // header declares 46.
    void *networking_sockets_010 =
        client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets010");
    void *networking_sockets_013 =
        client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets013");
    check_iface("SteamNetworkingSockets010", networking_sockets_010, 46);
    check_iface("SteamNetworkingSockets013", networking_sockets_013, 47);
    check_null("SteamNetworkingSockets012 (current macro, 47/46 mismatch)",
               client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets012"));
    // Slot 12 is SendMessages: 010 has 3 args; 013 adds
    // bDeleteFailedMessages as a fourth argument.
    check_slot_differs("SteamNetworkingSockets013 vs 010", networking_sockets_013,
                       networking_sockets_010, 12);

    // STEAMUGC 011 / 018 / 019 / 020 / 021.
    void *ugc_018 = client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION018");
    check_iface("STEAMUGC_INTERFACE_VERSION011",
                client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION011"), 75);
    check_iface("STEAMUGC_INTERFACE_VERSION018", ugc_018, 90);
    check_iface("STEAMUGC_INTERFACE_VERSION019",
                client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION019"), 91);
    check_iface("STEAMUGC_INTERFACE_VERSION020",
                client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION020"), 94);
    check_iface("STEAMUGC_INTERFACE_VERSION021",
                client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION021"), 99);
    // UGC012–017 are rejected: their overload orders or method counts do not
    // match the vendored SDK declarations used by the source ABI checker.
    for (int version = 12; version <= 17; ++version) {
        char interface_version[64];
        std::snprintf(interface_version, sizeof(interface_version),
                      "STEAMUGC_INTERFACE_VERSION%03d", version);
        check_null(interface_version, client->GetISteamUGC(user, pipe, interface_version));
    }

    // SteamUser001 / 008.
    check_iface("SteamUser001", client->GetISteamUser(user, pipe, "SteamUser001"), 28);
    check_iface("SteamUser008", client->GetISteamUser(user, pipe, "SteamUser008"), 7);

    // STEAMREMOTEPLAY_INTERFACE_VERSION002.
    check_iface("STEAMREMOTEPLAY_INTERFACE_VERSION002",
                client->GetISteamRemotePlay(user, pipe, "STEAMREMOTEPLAY_INTERFACE_VERSION002"), 8);

    // SteamClient001 / 021 are handed out by SteamInternal_CreateInterface.
    check_iface("SteamClient001", SteamInternal_CreateInterface("SteamClient001"), 13);
    check_iface("SteamClient021", SteamInternal_CreateInterface("SteamClient021"), 40);

    // SteamFriends001 / 018.
    check_iface("SteamFriends001", client->GetISteamFriends(user, pipe, "SteamFriends001"), 27);
    check_iface("SteamFriends018", client->GetISteamFriends(user, pipe, "SteamFriends018"), 78);

    // Unsupported versions must return NULL. Every getter used here
    // exists in client/dll/steam_client.h (ISteamClient). There is no
    // dedicated GetISteamBilling there, so SteamBilling002 is probed
    // through GetISteamGenericInterface, which returns NULL for it.
    check_null("SteamUser002 (unsupported)",
               client->GetISteamUser(user, pipe, "SteamUser002"));
    check_null("SteamUtils011 (unsupported)",
               client->GetISteamUtils(pipe, "SteamUtils011"));
    check_null("STEAMAPPS_INTERFACE_VERSION009 (unsupported)",
               client->GetISteamApps(user, pipe, "STEAMAPPS_INTERFACE_VERSION009"));
    check_null("STEAMREMOTEPLAY_INTERFACE_VERSION003 (unsupported)",
               client->GetISteamRemotePlay(user, pipe, "STEAMREMOTEPLAY_INTERFACE_VERSION003"));
    check_null("SteamBilling002 (unsupported, via generic)",
               client->GetISteamGenericInterface(user, pipe, "SteamBilling002"));

    client->BReleaseSteamPipe(pipe);
    SteamAPI_Shutdown();

    if (failures) {
        printf("FAIL: %d check(s) failed\n", failures);
        return 1;
    }
    printf("PASS: all legacy vtable checks passed\n");
    return 0;
}
