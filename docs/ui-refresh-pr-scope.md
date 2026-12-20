# SAPIE UI Refresh — PR Scope

This tracking note establishes the implementation scope for the UI refresh.

## Guardrails

- Preserve the Rune-native Rust launcher and existing application routes, commands, authentication, game launching, metadata, cache, and backend behavior.
- Treat the supplied `sapie-ui-refresh-plan(1).zip` as the visual reference pack. Its `PLAN.md` provides the page-by-page design direction and its four WebP files are screenshot references.
- Keep the login artwork original; do not copy game key art, characters, logos, or the external mood-board image.
- Keep actions truthful to implemented capabilities. In particular, do not imply SAPIE can install games when no installer integration exists; use executable configuration/locate actions where appropriate.

## Implementation scope

1. Login: immersive, locally bundled, original 4K artwork with a readable darkened form surface.
2. Global shell: Steam-inspired top navigation, compact app/social/account menus, one Preview indicator, accessible focus and reduced-motion behavior.
3. Library: search/add controls, compact grid inspector, clickable list rows, truthful install/configuration status, tidy action clusters.
4. Game Details: full-bleed hero, metadata/sidebar, accurate rating display only where actual values exist, clean description and screenshot gallery.
5. Settings, Logs, Friends, Requests, Blocked, Lobbies, and Activity: 760px content cap, compact two-column rows, consistent surfaces and controls.
6. Verification: build and test the native client, inspect visual output where available, and address all failures introduced by this change.

## Validation checklist

- [ ] Confirm the target branch is synchronized with `dev-client`.
- [ ] Preserve the existing Rune UI architecture and app behavior.
- [ ] Add and optimize the original login background asset in the repository.
- [ ] Run formatting, lint, tests, and platform builds supported by CI.
- [ ] Review the PR diff for clipped text, duplicated navigation/status UI, inaccessible controls, and misleading actions.
