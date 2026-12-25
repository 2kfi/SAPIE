/* Old-game simulation: a "client" compiled only against historical
 * (spec-derived) interface headers plus the public steam_api.h.
 * It requests interfaces by exact historical version string through the
 * public ISteamClient API, the way an older game binary would, and calls
 * the methods whose arity changed between versions:
 *  - SteamNetworkingSockets013::SendMessages (slot 12, 4 args; v012 had 3)
 *  - STEAMUGC_INTERFACE_VERSION018::SetItemTags (slot 48, 3 args; v017 had 2)
 * On Win32 x86 a layout alias would corrupt the stack (thiscall cleanup);
 * on other platforms these calls at least prove dispatch reaches the
 * ABI-layout adapters. Safe-default results are asserted, not parity.
 */
#include <steam_api.h>
#include <isteamnetworkingsockets013.h>
#include <isteamugc018.h>
#include <isteamuser001.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;

static void check(const char *what, bool ok)
{
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok)
        ++failures;
}

int main()
{
#ifdef _WIN32
    _putenv_s("SteamAppId", "480");
#else
    setenv("SteamAppId", "480", 1);
#endif

    if (!SteamAPI_Init())
    {
        std::printf("FAIL: SteamAPI_Init returned false (cannot run old-client sim)\n");
        return 2;
    }

    ISteamClient *client = SteamClient();
    check("SteamClient() non-null", client != nullptr);
    if (!client)
        return 1;

    HSteamPipe pipe = client->CreateSteamPipe();
    check("CreateSteamPipe non-zero", pipe != 0);
    HSteamUser user = client->ConnectToGlobalUser(pipe);
    check("ConnectToGlobalUser non-zero", user != 0);
    if (!user)
        return 1;

    // SteamUser001 via the historical getter (slot layout differs from modern).
    ISteamUser001 *user001 =
        reinterpret_cast<ISteamUser001 *>(client->GetISteamUser(user, pipe, "SteamUser001"));
    check("SteamUser001 non-null", user001 != nullptr);
    if (user001)
    {
        volatile bool logged_on = user001->BLoggedOn();
        (void)logged_on; // call survived through historical vtable; value is impl-defined
        check("SteamUser001::BLoggedOn call survived", true);
    }

    // SteamNetworkingSockets013 via generic interface, called with v013 arity.
    void *sockets013_raw = client->GetISteamGenericInterface(user, pipe, "SteamNetworkingSockets013");
    check("SteamNetworkingSockets013 non-null (not aliased/null)", sockets013_raw != nullptr);
    if (sockets013_raw)
    {
        ISteamNetworkingSockets013 *sockets013 =
            reinterpret_cast<ISteamNetworkingSockets013 *>(sockets013_raw);
        // 4-arg v013 SendMessages: on an incompatible adapter this call has
        // the wrong stack footprint on Win32 x86; surviving it is the check.
        sockets013->SendMessages(0, nullptr, nullptr, true);
        check("SteamNetworkingSockets013::SendMessages(4 args) survived", true);
        check("SteamNetworkingSockets013::ReceiveMessagesOnConnection == 0",
              sockets013->ReceiveMessagesOnConnection(0, nullptr, 0) == 0);
    }

    // STEAMUGC018 via historical getter, called with v018 arity.
    ISteamUGC018 *ugc018 =
        reinterpret_cast<ISteamUGC018 *>(client->GetISteamUGC(user, pipe, "STEAMUGC_INTERFACE_VERSION018"));
    check("STEAMUGC018 non-null (not aliased/null)", ugc018 != nullptr);
    if (ugc018)
    {
        SteamParamStringArray_t tags;
        std::memset(&tags, 0, sizeof(tags));
        // 3-arg v018 SetItemTags (adapter safe-default: false).
        bool ok = ugc018->SetItemTags(0, &tags, true);
        check("STEAMUGC018::SetItemTags(3 args) == false (safe default)", ok == false);
    }

    // Unsupported versions must stay NULL (no fabricated ABI).
    check("SteamUser002 unsupported -> NULL",
          client->GetISteamUser(user, pipe, "SteamUser002") == nullptr);
    check("STEAMAPPS_INTERFACE_VERSION009 unsupported -> NULL",
          client->GetISteamGenericInterface(user, pipe, "STEAMAPPS_INTERFACE_VERSION009") == nullptr);

    SteamAPI_Shutdown();
    std::printf("old_client_sim_test: %s (%d failures)\n", failures ? "FAIL" : "PASS", failures);
    return failures ? 1 : 0;
}
