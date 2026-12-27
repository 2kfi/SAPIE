# Gate 8 verification note: statistics persist on the Go server

Status: **partially verified (not release-gate complete)**.

This note records evidence reviewed for SAPIE-PLAN Gate 8 ("Statistics persist on the Go server").
It is verification-only: no client/server runtime behavior was changed.

## Evidence reviewed

- `server/internal/state/state_test.go`
  - `TestSetStatsPersistsAndScopesByAppID` uses a file-backed SQLite DB, writes stats, closes the store, reopens the same DB file, then confirms persisted values and appid scoping.
  - `TestSetStatsRejectsInvalidBatchAtomically` confirms invalid batches are rejected and do not corrupt previously stored stats.
- `server/internal/session/session_test.go`
  - `TestStatsSetPersistsAuthenticatedAccount` confirms an authenticated StatsSet is stored.
  - `TestTicketValidateAndStatsOverTCPWithRestart` (TCP, multi-client) confirms:
    - valid StatsSet receives `StatsSetResponse{ok=true}`;
    - invalid duplicate-name batch receives `ok=false` with an error and does not overwrite the accepted value;
    - a second client can read the accepted stat over StatsGet (cross-client persistence/read path);
    - after closing connections, stopping the server, closing/reopening the same DB file, and restarting the server, StatsGet returns the persisted value.
- `server/internal/session/session.go` persists StatsSet through `store.SetStats(...)` and returns `StatsSetResponse`; StatsGet reads through `store.StatsOf(...)`.
- `server/internal/state/state.go` stores stats in SQLite table `stats` (`SetStats` upsert, `StatsOf` query).
- `server/migrations/001_init.sql` defines the `stats` table.
- `tools/harness/main.go` includes `PASS StatsSet ack honesty and cross-client persistence` (in-memory harness path; not a disk-restart proof).

## Commands run (this verification PR)

```powershell
cd server
go test ./internal/state ./internal/session -count=1
```

Result: PASS (`ok github.com/sapie/sapie/server/internal/state`, `ok github.com/sapie/sapie/server/internal/session`).

## Remaining gaps (gate not complete)

- No real Steam game/client StoreStats end-to-end evidence.
- No full Steamworks UserStats/UserStatsStored runtime semantics proof beyond existing ci_new callback runtime test evidence referenced in SAPIE-PLAN.
- No multi-app stress/load or exhaustive failure-mode/runtime coverage.
- Harness proves cross-client ack/read in memory; disk-restart persistence is proven by Go tests, not by harness.

## Conclusion

The Go server persistence path for SAPIE stats is evidenced by file-backed store tests and a TCP restart integration test. Gate 8 should remain open until the remaining real-client/runtime acceptance criteria are evidenced.
