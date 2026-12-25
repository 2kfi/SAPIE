# TODO

## Follow-ups (non-blocking, from PR #96 review)

- [ ] `client/dll/steam_user.h` (`RequestEncryptedAppTicket` SAPIE path): tighten wording. The SAPIE web API ticket token is locally constructed with a non-secret digest (FNV-32) and is not a server MAC/secret-signed Steam ticket; avoid calling it "server-authenticated" / "tamper-evident" in a way that overstates assurance. Keep it explicit that it is not Steam-encrypted and not Steam ownership proof.
- [ ] `SAPIE-PLAN.md`: clean up stale V1-07/V1-08 evidence wording left from earlier iterations (e.g. "uncommitted, pending review/CI" / old "explicit fail" web-ticket note) so it matches the current PR state.
- [ ] `client/harness/callback_runtime_test.cpp`: consider adding negative/runtime-failure callback cases (invalid/tampered ticket, timeout, StatsSet reject -> `UserStatsStored_t` fail) in addition to the current happy-path callback proof.
- [ ] `client/harness/callback_runtime_test.cpp`: remove or validate the unused `[steam_id]` CLI argument.
- [ ] Ticket request/validation wait path (`client/dll/base.cpp`): evaluate whether bounded SAPIE ticket wait/pump under manager lock needs a responsiveness follow-up (current behavior is bounded and consistent with existing style).
