#include "../dll/common_includes.h"
#ifdef PRINT_DEBUG
#undef PRINT_DEBUG
#endif
#define PRINT_DEBUG(...)
#include "../dll/base.h"
#include "../dll/network.h"
#include "../dll/settings.h"
#include "../dll/local_storage.h"
#include "../dll/steam_user_stats.h"
#include "../sapie/local_mirror.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <thread>

struct Captured {
    std::atomic<bool> got_ticket_response{false};
    std::atomic<uint32> ticket_handle{0};
    std::atomic<int> ticket_result{0};
    std::atomic<bool> got_validate{false};
    std::atomic<int> validate_response{999};
    std::atomic<uint64> validate_steam_id{0};
    std::atomic<bool> got_stats_stored{false};
    std::atomic<int> stats_result{999};
    std::atomic<uint64> stats_game_id{0};
};
static Captured g_cap;

class TicketResponseCb : public CCallbackBase {
public:
    TicketResponseCb() { m_nCallbackFlags = 0; m_iCallback = GetAuthSessionTicketResponse_t::k_iCallback; }
    void Run(void *pvParam) {
        auto *p = (GetAuthSessionTicketResponse_t *)pvParam;
        g_cap.ticket_handle = p->m_hAuthTicket;
        g_cap.ticket_result = (int)p->m_eResult;
        g_cap.got_ticket_response = true;
        std::fprintf(stderr, "[cb] GetAuthSessionTicketResponse_t handle=%u result=%d\n", (unsigned)p->m_hAuthTicket, (int)p->m_eResult);
    }
    void Run(void *pvParam, bool, SteamAPICall_t) { Run(pvParam); }
    int GetCallbackSizeBytes() { return sizeof(GetAuthSessionTicketResponse_t); }
};

class ValidateCb : public CCallbackBase {
public:
    ValidateCb() { m_nCallbackFlags = 0; m_iCallback = ValidateAuthTicketResponse_t::k_iCallback; }
    void Run(void *pvParam) {
        auto *p = (ValidateAuthTicketResponse_t *)pvParam;
        g_cap.validate_steam_id = p->m_SteamID.ConvertToUint64();
        g_cap.validate_response = (int)p->m_eAuthSessionResponse;
        g_cap.got_validate = true;
        std::fprintf(stderr, "[cb] ValidateAuthTicketResponse_t steam_id=%llu response=%d\n",
            (unsigned long long)p->m_SteamID.ConvertToUint64(), (int)p->m_eAuthSessionResponse);
    }
    void Run(void *pvParam, bool, SteamAPICall_t) { Run(pvParam); }
    int GetCallbackSizeBytes() { return sizeof(ValidateAuthTicketResponse_t); }
};

class StatsStoredCb : public CCallbackBase {
public:
    StatsStoredCb() { m_nCallbackFlags = 0; m_iCallback = UserStatsStored_t::k_iCallback; }
    void Run(void *pvParam) {
        auto *p = (UserStatsStored_t *)pvParam;
        g_cap.stats_game_id = p->m_nGameID;
        g_cap.stats_result = (int)p->m_eResult;
        g_cap.got_stats_stored = true;
        std::fprintf(stderr, "[cb] UserStatsStored_t game_id=%llu result=%d\n",
            (unsigned long long)p->m_nGameID, (int)p->m_eResult);
    }
    void Run(void *pvParam, bool, SteamAPICall_t) { Run(pvParam); }
    int GetCallbackSizeBytes() { return sizeof(UserStatsStored_t); }
};

static bool pump_until(Networking *net, SteamCallResults *results, SteamCallBacks *callbacks,
                       const std::function<bool()> &pred, int ms)
{
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
    while (std::chrono::steady_clock::now() < deadline) {
        net->Run();
        callbacks->runCallBacks();
        results->runCallResults();
        if (pred()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    net->Run(); callbacks->runCallBacks(); results->runCallResults();
    return pred();
}

static void fail(const char *msg) { std::fprintf(stderr, "FAIL: %s\n", msg); std::fflush(stderr); std::exit(1); }

int main(int argc, char **argv)
{
    std::setvbuf(stdout, NULL, _IONBF, 0);
    std::setvbuf(stderr, NULL, _IONBF, 0);
    std::fprintf(stderr, "[runtime] starting callback runtime harness\n");
    const char *host = argc > 1 ? argv[1] : "127.0.0.1";
    uint16 port = argc > 2 ? (uint16)std::atoi(argv[2]) : 0;
    const char *user = argc > 3 ? argv[3] : "alice";
    const char *pass = argc > 4 ? argv[4] : "alice-pw";
    const char *expected_steam_id = argc > 5 ? argv[5] : NULL;
    if (port == 0) { std::fprintf(stderr, "usage: %s <host> <port> <user> <pass> [steam_id]\n", argv[0]); return 2; }

    Settings settings_client(CSteamID(), CGameID(480), "cli", "en", false);
    settings_client.sapie_enabled = true;
    settings_client.sapie_host = host;
    settings_client.sapie_port = port;
    settings_client.sapie_username = user;
    settings_client.sapie_password = pass;

    std::set<IP_PORT> broadcasts;
    SteamCallResults results;
    SteamCallBacks callbacks(&results);
    Networking net(settings_client.get_local_steam_id(), 480, 0, &broadcasts, false, &callbacks);
    net.connect_to_server(&settings_client);

    TicketResponseCb tcb;
    ValidateCb vcb;
    StatsStoredCb scb;
    callbacks.addCallBack(GetAuthSessionTicketResponse_t::k_iCallback, &tcb);
    callbacks.addCallBack(ValidateAuthTicketResponse_t::k_iCallback, &vcb);
    callbacks.addCallBack(UserStatsStored_t::k_iCallback, &scb);

    Auth_Ticket_Manager mgr(&settings_client, &net, &callbacks);

    // Allow SAPIE login/connect to complete.
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(5000);
    while (std::chrono::steady_clock::now() < deadline) {
        net.Run(); callbacks.runCallBacks(); results.runCallResults();
        if (net.sapie_connected()) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    if (!net.sapie_connected()) fail("SAPIE client did not connect/login in time");

    char ticket_buf[1024] = {};
    uint32 ticket_len = 0;
    HAuthTicket h = mgr.getTicket(ticket_buf, sizeof(ticket_buf), &ticket_len);
    if (h == 0) fail("getTicket returned 0 (no server ticket)");
    if (!pump_until(&net, &results, &callbacks, []{ return g_cap.got_ticket_response.load(); }, 8000))
        fail("GetAuthSessionTicketResponse_t not received");
    if (g_cap.ticket_result.load() != (int)k_EResultOK) fail("GetAuthSessionTicketResponse_t not OK");
    if (g_cap.ticket_handle.load() == 0) fail("GetAuthSessionTicketResponse_t handle missing");
    std::printf("PASS runtime GetAuthSessionTicketResponse_t handle=%u result=%d\n", (unsigned)g_cap.ticket_handle.load(), g_cap.ticket_result.load());

    CSteamID self = settings_client.get_local_steam_id();
    EBeginAuthSessionResult begin = mgr.beginAuth(ticket_buf, (int)ticket_len, self);
    if (begin != k_EBeginAuthSessionResultOK) fail("BeginAuthSession did not return OK (pending server validation)");
    if (!pump_until(&net, &results, &callbacks, []{ return g_cap.got_validate.load(); }, 8000))
        fail("ValidateAuthTicketResponse_t not received");
    if (g_cap.validate_response.load() != (int)k_EAuthSessionResponseOK) fail("ValidateAuthTicketResponse_t not OK");
    std::printf("PASS runtime ValidateAuthTicketResponse_t steam_id=%llu response=%d\n", (unsigned long long)g_cap.validate_steam_id.load(), g_cap.validate_response.load());

    Local_Storage ls("sapie-callback-runtime-test");
    Steam_User_Stats stats(&settings_client, &ls, &results, &callbacks, NULL, &net);
    auto ready = std::chrono::steady_clock::now() + std::chrono::milliseconds(4000);
    while (std::chrono::steady_clock::now() < ready) {
        net.Run(); callbacks.runCallBacks(); results.runCallResults();
        if (stats.RequestCurrentStats()) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    pump_until(&net, &results, &callbacks, []{ return false; }, 500);
    stats.SetStat("runtime_kills", 7);
    if (!stats.StoreStats()) fail("StoreStats returned false");
    if (!pump_until(&net, &results, &callbacks, []{ return g_cap.got_stats_stored.load(); }, 8000))
        fail("UserStatsStored_t not received");
    if (g_cap.stats_result.load() != (int)k_EResultOK) fail("UserStatsStored_t not OK");
    std::printf("PASS runtime UserStatsStored_t game_id=%llu result=%d\n", (unsigned long long)g_cap.stats_game_id.load(), g_cap.stats_result.load());

    std::printf("PASS callback runtime harness\n");
    return 0;
}
