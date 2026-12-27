/* Verification-only: SteamCallResults / SteamCallBacks lifecycle regression.
 * Exercises the existing callback/call-result machinery without a server.
 * This does not prove game-specific Steamworks ABI/layout behavior.
 */
#include "../dll/common_includes.h"
#ifdef PRINT_DEBUG
#undef PRINT_DEBUG
#endif
#define PRINT_DEBUG(...)
#include "../dll/base.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

static int g_failures = 0;

#define CHECK(name, cond) do { \
    if (!(cond)) { \
        std::fprintf(stderr, "FAIL: %s\n", name); \
        ++g_failures; \
    } else { \
        std::fprintf(stderr, "PASS: %s\n", name); \
    } \
} while (0)

struct TestResult {
    int value = 0;
};

static const int kTestCallbackId = 100001;

class CountingCallResult : public CCallbackBase {
public:
    int count = 0;
    SteamAPICall_t last_api_call = 0;
    int last_value = -1;
    int expected_callback = kTestCallbackId;
    CountingCallResult() { m_nCallbackFlags = 0; m_iCallback = expected_callback; }
    void Run(void *pvParam) {
        auto *p = (TestResult *)pvParam;
        ++count;
        last_value = p->value;
    }
    void Run(void *pvParam, bool, SteamAPICall_t hSteamAPICall) {
        auto *p = (TestResult *)pvParam;
        ++count;
        last_value = p->value;
        last_api_call = hSteamAPICall;
    }
    int GetCallbackSizeBytes() { return sizeof(TestResult); }
};

class CountingCompleted : public CCallbackBase {
public:
    int count = 0;
    SteamAPICall_t last_api_call = 0;
    int last_callback = 0;
    CountingCompleted() { m_nCallbackFlags = 0; m_iCallback = SteamAPICallCompleted_t::k_iCallback; }
    void Run(void *pvParam) {
        auto *p = (SteamAPICallCompleted_t *)pvParam;
        ++count;
        last_api_call = p->m_hAsyncCall;
        last_callback = p->m_iCallback;
    }
    void Run(void *pvParam, bool, SteamAPICall_t) { Run(pvParam); }
    int GetCallbackSizeBytes() { return sizeof(SteamAPICallCompleted_t); }
};

class CountingCallback : public CCallbackBase {
public:
    int count = 0;
    int last_value = -1;
    explicit CountingCallback(int cb_id) { m_nCallbackFlags = 0; m_iCallback = cb_id; }
    void Run(void *pvParam) {
        auto *p = (TestResult *)pvParam;
        ++count;
        last_value = p->value;
    }
    void Run(void *pvParam, bool, SteamAPICall_t) { Run(pvParam); }
    int GetCallbackSizeBytes() { return sizeof(TestResult); }
};

static void run_results(SteamCallResults &results)
{
    // SteamCallResults::runCallResults() unlocks/relocks global_mutex around
    // callback dispatch, so the caller must hold the lock (matches RunCallbacks).
    global_mutex.lock();
    results.runCallResults();
    global_mutex.unlock();
}

static void test_callresult_dispatch_and_payload()
{
    SteamCallResults results;
    CountingCallResult cb;
    TestResult payload{};
    payload.value = 42;

    SteamAPICall_t api_call = generate_steam_api_call_id();
    results.addCallResult(api_call, kTestCallbackId, &payload, sizeof(payload), 0.0, true);
    results.addCallBack(api_call, &cb);

    // timeout 0.0 means ready immediately; run once after creation.
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    run_results(results);

    CHECK("callresult dispatches once", cb.count == 1);
    CHECK("callresult payload delivered", cb.last_value == 42);
    CHECK("callresult receives matching api_call", cb.last_api_call == api_call);
}

static void test_multiple_listeners_same_callresult()
{
    SteamCallResults results;
    CountingCallResult a;
    CountingCallResult b;
    TestResult payload{};
    payload.value = 7;
    SteamAPICall_t api_call = generate_steam_api_call_id();
    results.addCallResult(api_call, kTestCallbackId, &payload, sizeof(payload), 0.0, true);
    results.addCallBack(api_call, &a);
    results.addCallBack(api_call, &b);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    run_results(results);

    CHECK("multiple listeners: first receives result", a.count == 1 && a.last_value == 7);
    CHECK("multiple listeners: second receives result", b.count == 1 && b.last_value == 7);
    CHECK("multiple listeners: first api_call matches", a.last_api_call == api_call);
    CHECK("multiple listeners: second api_call matches", b.last_api_call == api_call);
}

static void test_unregister_callresult_prevents_dispatch()
{
    SteamCallResults results;
    CountingCallResult cb;
    TestResult payload{};
    payload.value = 99;
    SteamAPICall_t api_call = generate_steam_api_call_id();
    // Give the result a future deadline so we can unregister before dispatch.
    results.addCallResult(api_call, kTestCallbackId, &payload, sizeof(payload), 1.0, true);
    results.addCallBack(api_call, &cb);
    results.rmCallBack(api_call, &cb);
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));
    run_results(results);

    CHECK("unregistered callresult is not dispatched", cb.count == 0);
}

static void test_register_after_result_before_dispatch()
{
    SteamCallResults results;
    CountingCallResult cb;
    TestResult payload{};
    payload.value = 55;
    SteamAPICall_t api_call = generate_steam_api_call_id();
    // Result exists now; listener registers before the ready window elapses.
    results.addCallResult(api_call, kTestCallbackId, &payload, sizeof(payload), 0.05, true);
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    results.addCallBack(api_call, &cb);
    std::this_thread::sleep_for(std::chrono::milliseconds(80));
    run_results(results);

    CHECK("listener registered after result creation receives dispatch", cb.count == 1);
    CHECK("late-registered listener gets payload", cb.last_value == 55);
    CHECK("late-registered listener gets api_call", cb.last_api_call == api_call);
}

static void test_call_completed_notification()
{
    SteamCallResults results;
    CountingCallResult cb;
    CountingCompleted completed;
    TestResult payload{};
    payload.value = 13;
    results.addCallCompleted(&completed);

    SteamAPICall_t api_call = generate_steam_api_call_id();
    results.addCallResult(api_call, kTestCallbackId, &payload, sizeof(payload), 0.0, true);
    results.addCallBack(api_call, &cb);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    run_results(results);

    CHECK("callresult callback dispatched", cb.count == 1);
    CHECK("SteamAPICallCompleted_t dispatched", completed.count == 1);
    CHECK("SteamAPICallCompleted_t carries api_call", completed.last_api_call == api_call);
    CHECK("SteamAPICallCompleted_t carries callback id", completed.last_callback == kTestCallbackId);

    // After unregistering completed listener, no further completion dispatch.
    results.rmCallCompleted(&completed);
    CountingCallResult cb2;
    TestResult payload2{};
    payload2.value = 14;
    SteamAPICall_t api_call2 = generate_steam_api_call_id();
    results.addCallResult(api_call2, kTestCallbackId, &payload2, sizeof(payload2), 0.0, true);
    results.addCallBack(api_call2, &cb2);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    run_results(results);

    CHECK("callresult still dispatched after completed unregister", cb2.count == 1);
    CHECK("unregistered completed listener not called again", completed.count == 1);
}

static void test_steamcallbacks_register_unregister_and_dispatch()
{
    SteamCallResults results;
    SteamCallBacks callbacks(&results);
    CountingCallback cb(12345);
    TestResult payload{};
    payload.value = 77;

    callbacks.addCallBack(12345, &cb);
    callbacks.addCBResult(12345, &payload, sizeof(payload), 0.0, false);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    run_results(results);
    callbacks.runCallBacks();

    CHECK("SteamCallBacks dispatches registered callback", cb.count == 1);
    CHECK("SteamCallBacks delivers payload", cb.last_value == 77);

    // After unregister, a new result must not be delivered.
    callbacks.rmCallBack(12345, &cb);
    TestResult payload2{};
    payload2.value = 88;
    callbacks.addCBResult(12345, &payload2, sizeof(payload2), 0.0, false);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    run_results(results);
    callbacks.runCallBacks();

    CHECK("unregistered SteamCallBacks callback not dispatched", cb.count == 1);
}

static void test_steamcallbacks_result_before_registration()
{
    // addCBResult stores the result; a later addCallBack posts stored results
    // to the newly registered callback (existing implementation behavior).
    SteamCallResults results;
    SteamCallBacks callbacks(&results);
    CountingCallback cb(23456);
    TestResult payload{};
    payload.value = 66;

    callbacks.addCBResult(23456, &payload, sizeof(payload), 0.0, false);
    callbacks.addCallBack(23456, &cb); // should schedule stored result for this cb
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    run_results(results);
    callbacks.runCallBacks();

    CHECK("SteamCallBacks delivers stored result to later-registered callback", cb.count == 1);
    CHECK("SteamCallBacks stored-result payload matches", cb.last_value == 66);
}

int main()
{
    std::setvbuf(stdout, NULL, _IONBF, 0);
    std::setvbuf(stderr, NULL, _IONBF, 0);
    std::fprintf(stderr, "[callback-lifecycle] start\n");

    test_callresult_dispatch_and_payload();
    test_multiple_listeners_same_callresult();
    test_unregister_callresult_prevents_dispatch();
    test_register_after_result_before_dispatch();
    test_call_completed_notification();
    test_steamcallbacks_register_unregister_and_dispatch();
    test_steamcallbacks_result_before_registration();

    if (g_failures) {
        std::fprintf(stderr, "callback_lifecycle_test: %d failure(s)\n", g_failures);
        return 1;
    }
    std::fprintf(stderr, "callback_lifecycle_test: PASS\n");
    return 0;
}
