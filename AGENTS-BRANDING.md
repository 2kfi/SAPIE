# SAPIE branding agent guide

This guide governs changes to SAPIE's visual identity and brand assets. Read
`design/identity.md` first; it is the source of truth for the name, mark concept, palette, type,
voice, motion and artwork rules. Also read `AGENTS-UI.md` for the application visual language and
`docs/verification/0.5-identity-gate.md` for the current evidence and unresolved G1 decisions.

## Current status

G1 is **NOT PASSED**. The user and chief own that decision, as recorded in `plan.md` section 13.8.
The nested candidate-A mark is a provisional implementation choice, not an approved final identity.
Do not describe the mark, wordmark, app icon, tray art, monogram motif or identity system as final.

## Rules

- Keep SAPIE uppercase. Follow the tagline, product wording and quiet, factual voice in
  `design/identity.md`.
- Preserve the documented keyhole/play mark concept and candidate status. Do not switch to candidate
  B or C, produce final exports, or claim a direction was selected without the G1 decision.
- Do not resolve the outstanding type-weight, monogram-motif or muted-text contrast decisions on
  behalf of the user. Record evidence and clearly list open decisions instead.
- Treat `design/tokens.css` as the sole token source. Regenerate Rust tokens with
  `python3 tools/gen-rust-ui-tokens.py` after token changes; do not hand-edit generated values.
- Keep Manrope for interface text and IBM Plex Mono for machine values, subject to the unresolved G1
  type decision. Do not add remote font dependencies, gradients, glow, glass or a second accent.
- Game artwork must come from the user's files or real metadata. Missing art uses the deterministic
  App ID monogram. Never invent covers, avatars, players, activity, statistics or testimonials.
- The active desktop launcher is Rust/Rune under `launcher/native`. Qt/QML files and prototype
  captures described in the historical G1 record are not the active desktop implementation.
- CI screenshots must come from the real Rune renderer. Do not substitute mockups or fabricated
  images for runtime evidence. Passing capture checks does not replace human visual and interaction
  review.
- Keep copy factual and consistent with the antislop rules, including no em dash characters.

## G1 evidence

Update `docs/verification/0.5-identity-gate.md` when evidence changes. Record the exact commit,
verification method, screenshots and any limitations. G1 can only be marked passed after the owner
decision and all criteria in `plan.md` section 13.8 are satisfied. Never sign off the gate in an
implementation change.
