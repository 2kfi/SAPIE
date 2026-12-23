# SAPIE branding agent guide

This guide governs changes to SAPIE's visual identity and brand assets. Read
`design/identity.md` first; it is the source of truth for the name, mark concept, palette, type,
voice, motion and artwork rules. Also read `AGENTS-UI.md` for the application visual language and
`docs/verification/0.5-identity-gate.md` for the current G1 sign-off and evidence.

## Current status

G1 is **PASSED** by explicit owner sign-off on 2026-12-19. The owner approved the current Rune
identity and confirmed that the corrected palette is acceptable. The reviewed Rune screenshots
were captured by CI run
[50522703764](https://github.com/2kfi/SAPIE/actions/runs/50522703764).

Approved decisions:

- Mark direction: candidate A, Nested.
- Wordmark: Manrope at weight 700.
- Missing-cover fallback: keep the deterministic AppID-derived geometric tile.
- Muted text: `--text-muted` is `#969DA8`.
- Rune palette: retain the corrected sRGB rendering and violet accent `#B18AF0`.

G1 closes the identity and visual-direction gate. It does not sign off the separate platform,
release or core-functionality gates.

## Rules

- Keep SAPIE uppercase. Follow the tagline, product wording and quiet, factual voice in
  `design/identity.md`.
- Preserve the selected candidate-A Nested keyhole/play direction. Do not silently switch to B or C.
  Do not generate final art or describe provisional exports as final before G1 passes.
- Preserve the approved Manrope 700 wordmark weight and deterministic AppID monogram treatment.
  Do not reintroduce the superseded ExtraBold wording or an invented cover-art fallback.
- Treat `design/tokens.css` as the sole token source. Regenerate Rust tokens with
  `python3 tools/gen-rust-ui-tokens.py` after token changes; do not hand-edit generated values.
- Keep Manrope for interface text and IBM Plex Mono for machine values. Do not add remote font
  dependencies, gradients, glow, glass or a second accent.
- Game artwork must come from the user's files or real metadata. Missing art uses the deterministic
  AppID monogram. Never invent covers, avatars, players, activity, statistics or testimonials.
- The active desktop launcher is Rust/Rune under `launcher/native`. Qt/QML files and prototype
  captures described in the historical G1 record are not the active desktop implementation.
- CI screenshots must come from the real Rune renderer. Do not substitute mockups or fabricated
  images for runtime evidence. Passing capture checks does not replace human visual and interaction
  review.
- Keep copy factual and consistent with the antislop rules, including no em dash characters.

## G1 evidence

Update `docs/verification/0.5-identity-gate.md` when evidence changes. Record the exact commit,
verification method, screenshots and any limitations. Only the user can sign off G1. Never infer
approval from implementation or CI alone; record the user's explicit approval and date.


## Figma visual refresh (2026-12-23)

The owner requested alignment with the read-only Figma Library artboard `1:2`. Its warm dark
palette, pill controls, 78 px top navigation and 3:4 Library cover geometry supersede the previous
Rune surface colors and layout. Keep the approved Nested mark, Manrope and IBM Plex Mono assets.
Do not copy the Figma sample game images, labels, counts or playtime into production data.
The Rune framework remains pinned to an immutable upstream revision. This visual amendment is
awaiting review of fresh Rune captures; do not claim a new screenshot sign-off until those
captures are inspected.
- Figma shell override: render the approved Nested mark in pure white (`#FFFFFF`) across the launcher chrome. The historical violet G1 specimen does not apply to the Figma-matched desktop shell.
