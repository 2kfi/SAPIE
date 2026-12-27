# SAPIE brand guide

Read `AGENTS.md` and `design/identity.md` before changing brand-facing copy, marks, app assets or
product surfaces. This document translates the current identity into practical usage rules.

## 1. Positioning

SAPIE is a local-first native game launcher and self-hosted library for games the user already owns.
It connects a personal collection to an operator-managed SAPIE server for supported multiplayer and
account features. Keep the product description factual and do not imply that SAPIE replaces game
ownership, distribution rights or a game's own services.

- Public tagline: **Your games. Your server.**
- Descriptor: **Old Steam games, no Steam client.**
- Voice: quiet, confident, factual and direct.
- Do not describe SAPIE as an AI product, consumer storefront or generic game downloader.

## 2. Name and wordmark

- Always write the product name as **SAPIE**, in uppercase.
- Use Manrope at weight 700 for the wordmark, with tight tracking and the committed mark to its left.
- Do not expand the acronym in navigation or routine product copy.
- Attribution may be written as `2kfi/SAPIE` or `SAPIE Rust core`.

## 3. Mark and app assets

- Use the committed Nested candidate A asset from
  `design/icons/mark-directions/candidate-a-nested.svg` in the Rune desktop shell.
- The native shell renders the mark in white. Do not recolour, stretch, rotate, add a glow or
  substitute a generic key, lock, shield, gamepad or play icon.
- The asset is still marked provisional and pending G1. Do not claim it is approved or create
  replacement final artwork before the sign-off evidence is updated.
- Keep clear space around the mark. At small sizes, preserve its silhouette rather than adding
  decorative detail.
- App, tray, installer and release assets must use the same committed identity direction. Do not
  silently use a different mark in one platform build.

## 4. Colour and typography

The canonical values are in `design/tokens.css`. Use them directly; do not create a separate brand
palette in the launcher or web UI.

- Main canvas: warm charcoal `#0D0A0B`, with neutral panel steps `#171214`, `#211A1D` and
  `#241D20`.
- Primary text and active surfaces: warm ivory `#F7F3F0`.
- Ink on ivory: dark `#0D0A0B`. This contrast is mandatory for every primary button and selected
  pill.
- Secondary text: `#B5ACA8`; muted text: `#8E8480`.
- Status only: green `#3DD68C`, amber `#E5A84C`, red `#F07070`, information blue `#93A4C8`.
- UI type: Manrope. Technical values: IBM Plex Mono. Fonts are bundled locally.

Do not use violet/purple, crimson or ember as brand accents. Do not add glass, blur, neon, glow,
gradient washes or fake acrylic.

## 5. Voice and microcopy

Use short, plain-spoken labels and action-first verbs: `Play`, `Install`, `Add game`,
`Open folder`, `Create lobby` and `Sign out`.

Errors say what failed and what the user can do next. Do not use hype, fake urgency, exclamation
marks in system messages, generic success claims or em dashes. Do not imply an operation completed
until the service reports success.

## 6. Game artwork and metadata

- Use user-selected local covers or verified provider artwork. The Rune Library uses 3:4 portrait
  covers; wide game-detail artwork may use a landscape crop.
- Missing local art uses the deterministic App ID-derived monogram. Do not invent cover art or
  use a generic grey box where a real cover is available.
- Never generate fictional screenshots, ratings, genres, release years, playtime, install state,
  players, reviews or testimonials.
- A missing value stays absent or uses an honest placeholder. Use the executable name when no
  provider title exists.
- Do not copy artwork, marks, names or account details from design-reference artboards.

## 7. Product-surface boundaries

- The Rune desktop app is native. Do not use web technology or a webview to implement it.
- The React app is the LAN web UI, not a second desktop launcher.
- Do not add unsupported storefront, download or social features to make a screen look complete.
- Preserve the distinction between a user's local game library and the server's operator-managed
  published package catalogue.
