# SAPIE UI implementation guide

Read `AGENTS.md` before changing UI. This guide applies to the active Rust/Rune desktop launcher
and the React LAN web UI. Desktop-specific layout details live in sections 19 and 20.

## 1. Scope and source of truth

- Active desktop app: `launcher/native`, implemented with Rust and Rune.
- LAN web app: `web/`, implemented with React, TypeScript and Vite.
- `client/src-tauri` is retained as historical 0.4 source. Do not add new desktop UI there.
- Keep desktop command wiring, state, persistence and navigation in the existing Rust/Rune app.
  Do not introduce Qt, QML, Tauri, WebView2, WebKitGTK, HTML or browser JavaScript into it.
- `AGENTS.md` controls architecture and security. `design/identity.md` controls identity and
  intentional exceptions. `design/tokens.css` is the canonical source for colour values.
  `AGENTS-BRANDING.md` governs brand usage.
- For the current Rune launcher, the latest amendments in `plan.md` sections 13.4.8 to 13.4.10
  supersede older 0.4 and exploratory refresh notes.

## 2. Design principles

SAPIE is a focused library for games the user already owns. Keep the interface quiet, precise,
artwork-led and dense enough for desktop use. The game artwork provides the colour; the application
chrome stays neutral. Prioritise hierarchy, legibility, predictable navigation and truthful state
over decorative effects.

Use a consistent 4px base spacing scale and prefer 8px multiples for section and page-level gaps.
Keep related controls grouped, align values, and avoid duplicate headings, banners, navigation
entries or repeated metrics.

## 3. Canonical colour tokens

Use the exact tokens in `design/tokens.css`. Do not create a parallel palette or hardcode variants
inside a screen.

| Token | Value | Usage |
| :--- | :--- | :--- |
| `--bg-app` | `#0D0A0B` | Main application canvas |
| `--bg-sidebar` | `#0D0A0B` | Continuous shell background |
| `--bg-panel` | `#171214` | Panels, cards and dense rows |
| `--bg-panel-hover` | `#211A1D` | Hover and nested surfaces |
| `--bg-elevated` | `#241D20` | Menus and dialogs |
| `--border-subtle` | `#342B2D` | Hairline dividers and card edges |
| `--border-strong` | `#514448` | Strong focus and selected boundaries |
| `--text-primary` | `#F7F3F0` | Main text |
| `--text-secondary` | `#B5ACA8` | Secondary text |
| `--text-muted` | `#8E8480` | Muted metadata, subject to contrast checks |
| `--accent` | `#F7F3F0` | Active navigation, focus and primary actions |
| `--accent-soft` | `#2C2426` | Quiet selected and preview surfaces |
| `--on-accent` | `#0D0A0B` | Required ink on ivory-filled controls |
| `--success` | `#3DD68C` | Real successful, ready or online state |
| `--warning` | `#E5A84C` | Pending, away or warning state |
| `--danger` | `#F07070` | Error and destructive state |
| `--info` | `#93A4C8` | Informational state |

An ivory-filled primary button or selected pill must use `--on-accent` for every foreground
label and glyph in default, hover and pressed states. Use `button_label_color(primary)` and
`tokens::on_accent()` in Rune. Secondary controls use the neutral surface tokens. Status colour
must always be accompanied by a readable text label.

Do not use generic violet/purple, crimson or ember as a brand accent. Do not add gradients, glows,
glass, blur or heavy shadows to create hierarchy. Semantic status colours remain allowed only for
their defined state.

## 4. Typography and numeric data

- UI and headings: locally bundled **Manrope**.
- Machine values: locally bundled **IBM Plex Mono** for paths, App IDs, Steam IDs, hashes and logs.
- Do not fetch fonts remotely or silently substitute a new font family.
- Keep to the identity scale: 12, 13, 14, 16, 20 and 24px. Use weight 400, 500, 600 or 700.
- Align counts, scores, sizes, IDs and percentages with tabular numerals.
- Do not use large marketing-style headings in launcher screens.

## 5. Desktop shell and navigation

The Rune launcher uses a compact floating top navigation. Do not add a persistent left sidebar.

- Left: the committed SAPIE mark and SAPIE menu, followed by Home, Library and the Social menu
  when server features are available.
- Right: Server and Downloads pills when there is sufficient width, Add game when the Add Game
  page is not active, Notifications when server features are available, and the Account menu.
- The SAPIE menu owns secondary destinations such as Server Library, Downloads, Settings, Logs,
  update checks and About. Avoid adding duplicate top-level entries for those destinations.
- At narrow widths, collapse Home/Library labels rather than allowing the header to overflow.
  Keep every remaining control reachable by keyboard.
- In isolated UI fixture mode only, show one small `Preview` status pill in the top navigation.
  Do not duplicate it in the account label, page heading or a second badge. Never show it in a
  normal user session.
- Menus must anchor to their trigger, open in the expected direction and remain above page cards.
  All icon-only controls need a meaningful accessible label.

## 6. Library and game surfaces

- The home page is a concise gaming hub based on saved activity: featured/recent games, favourites
  and the user's actual collection. Empty states must offer real Add game and Library actions.
- The dedicated Library remains the complete collection. Do not omit games to make a grid fit.
- Use the latest Figma 3:4 portrait cover geometry. Use a responsive grid with five columns around
  the 1280px reference width and six on wider desktops. Smaller widths use the existing tested
  breakpoints.
- Keep All, Recently Played, Favorites and Installed filters, search, sort by name or saved
  last-played time, and Grid/List controls. Counts must be derived from saved game records.
- Selecting a cover keeps the collection visible and opens the compact right-side inspector.
  Closing it returns the collection to full width. The full Game page remains a separate route.
- List rows stay compact, left-aligned and keyboard accessible. Keep the primary Play or Install
  action visible at rest. A row opens details while its action buttons remain independently
  operable.
- The inspector shows only available, real data: cover, title, executable path, install/launch
  state, App ID, last-launched information and valid actions. Do not invent playtime or disk size.
- Cover status overlays must remain readable over bright artwork. Keep a dark backing or scrim
  behind text when the actual artwork requires it.

## 7. Game details, settings and social pages

- Game details lead with the best available verified artwork and title, then actual provider
  metadata, install facts, detected interfaces and launch options.
- Configuration belongs in its dedicated dialog or page, not mixed into the media showcase.
- Settings, Logs and social surfaces use a readable maximum width near 760px. Prefer label/value
  rows, compact controls and hairline dividers.
- Use a critic-score meter for verified review data; never render five-star rating rows. Do not
  show a score, genre, year, screenshot count or player count unless a trusted source supplied it.
- The server social surface owns friends, requests, blocked users, lobbies and activity. Do not
  create fake presence or sample accounts in production.

## 8. Interaction and state requirements

- Preserve existing Rune command wiring, persistent state, routes, keyboard focus, controller
  navigation and accessibility roles.
- Every action must do what its label says. Do not render dead controls or unsupported actions.
- Every data surface needs explicit loading, empty, error and offline states where applicable.
  Errors name the failed operation and a useful next step.
- Destructive actions require a clear target and confirmation. Keep row actions independent from
  row navigation.
- Keep keyboard order aligned with visual order. Esc closes transient overlays where appropriate.
  Focus must remain visible on dark surfaces.

## 9. Motion

Motion is functional feedback, not decoration. Keep hover transitions around 120-180ms and menus
or dialogs around 140-200ms. Enter with ease-out and leave with ease-in. Respect reduced-motion
preferences and keep an in-app reduced-motion control only when it changes actual behavior.

Use Rune's native pressed/hover states for tactile feedback. Do not add bounce, spring, cursor
spotlights, magnetic effects, animated number counters, per-card cascades, looping backgrounds or
motion that competes with cover art. Navigation and popovers should remain responsive and
interruptible.

## 10. Anti-patterns

- No persistent left sidebar in the Rune desktop launcher.
- No glass, fake acrylic, decorative gradient wash, glow, neon or heavy drop shadow.
- No purple/violet or crimson brand accent; no obsolete ember identity.
- No duplicated navigation, status banners, preview indicators or repeated KPI rows.
- No invented artwork, game metadata, players, testimonials or activity.
- No five-star game-review display.
- No generic lock, shield or gamepad replacement for the committed SAPIE mark.
- No dead buttons, unlabeled icon buttons, hidden primary actions or placeholder UI that looks real.

## 19. Rune desktop library direction

The active desktop executable is `launcher/native`, built with Rust and Rune. It links
`launcher/core` directly as a Rust library. Keep the existing view/state/command boundary and
extend the current native components rather than porting the design to a web framework.

Home and Library are distinct destinations. Home provides a short path back into actual activity;
Library owns the complete collection. Use the cover-grid and inline inspector pattern. The inspector
must not replace or hide the collection, and the full Game page remains available separately.

The local cover path is owned by the user's profile. Store the canonical path, do not modify or
copy the original image, validate supported file types and sizes in the service layer, and use the
deterministic App ID/SHA-256 monogram when no local cover exists. No App ID means no generated
monogram.

## 20. Figma Library visual refresh

The read-only `SAPIE — Library` Figma artboard is a geometry and visual reference, not a source
of production artwork, names, account identity, counts or playtime. Its current Rune direction is
a warm dark canvas, compact floating navigation, pill controls, 3:4 covers, status overlay and a
five-column Library grid at the 1280px reference width.

Use the white Nested candidate mark in the Rune shell and retain Manrope for UI and IBM Plex Mono
for machine values. The candidate remains provisional until G1 sign-off. Keep the existing token
palette, keyboard and controller behavior, server state, navigation and all empty/loading/error/
offline states. Do not copy Playnite branding, game artwork or user/account data from the artboard.


## UI Craft, Layout & Anti-Slop Rules

- **Visual hierarchy first:** Surface the single primary metric, title, or state before secondary metadata.
- **8-point spacing grid:** Use consistent 8px spacing multiples across sections, cards, and toolbars. Never mix arbitrary gaps (e.g., 32px in one panel and 8px in an adjacent panel).
- **Constrained type scale:** Limit views to ~4 intentional font sizes rather than scattering ad-hoc sizes, weights, and colors.
- **Restrained color & depth:** Avoid default/generic purple gradients and loud chrome. Use neutral surfaces with intentional accents, subtle ambient lighting, full-bleed hero media where appropriate, and translucent layered surfaces for overlaid details. The current native identity still prohibits glass, blur and decorative gradients.
- **No filler or duplicated chrome:** Omit oversized welcome banners and cut redundant KPI rows when the same metric is already prominently visible in the main view.
- **Action placement & clarity:** Keep primary actions accessible near the top of the view. Use hover labels to clarify context where helpful (e.g., specifying which month/item an action applies to).
- **Grouping & navigation:** Group related cards together and give distinct categories their own breathing room. Prefer lighter top navigation over heavy sidebars where it simplifies hierarchy and reclaims space.
- **Data polish:** Include meaningful detail in charts/graphs, visually stack grouped cards when helpful, and use recognizable logos/icons instead of generic placeholders.

## Motion & Micro-Interaction Guidelines

- **Button press feedback:** Scale buttons down slightly on press and return smoothly on release. Use Rune's native `.press_scale` and a short non-overshooting `.press_motion`.
- **Sliding tab indicator:** Animate the active tab highlight across tabs with one stable `.matched(...).matched_in_place()` element.
- **Animated number counters:** Count values smoothly when they change. Use keyed digit transitions and animate the counter's layout width; retain tabular alignment.
- **Origin-anchored expansion:** Expand cards and panels from their original position so users retain spatial context. Use Rune's `.origin`, anchored overlays and short transitions.
- **Pointer polish (subtle, desktop):** Use small hover feedback on actionable cards where it improves affordance. Do not add cursor-tracking spotlights or magnetic movement where it competes with artwork or reduces precision.
- **Icon morphing:** Transition disclosure icons and toggle glyphs between states instead of hard-swapping them.
- **Expanding icon buttons:** Reveal a readable label on hover or keyboard focus for compact icon-only controls.
- **Directional slide transitions:** Move forward navigation in from the right and backward navigation in from the left. Keep the scroll viewport stable and animate only the route surface.
- **Animated sorting & reflow:** Animate existing items into their new positions when sorting or filtering. Keep stable keys so motion can be interrupted and retargeted.
- **Fluid drag-and-drop:** If a real drag-reorder operation exists, move surrounding items smoothly out of the way while dragging. Do not invent drag controls for a collection that has no reorder interaction.
- **Interruptible animations:** Ensure transitions reverse cleanly mid-flight when user input changes direction. Prefer proportional tweens or retargetable springs.
- **Animated undo:** If an operation has a real undo action, animate the removed item out and restore it to its exact previous position. Do not present undo UI for operations that cannot be reversed.

For this launcher, the active Rune-native motion must respect the in-app reduced-motion setting and the OS setting. Keep motion functional and restrained: no per-card entrance cascade, looping ambient animation, sound, glass, glow or decorative bounce. The current local library has no drag-reorder or undo workflow, so those rules apply when such real interactions are introduced rather than creating unsupported controls.
