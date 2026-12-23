# AGENTS-UI.md — SAPIE UI Design Direction

## 1. Design Goal

Build SAPIE's web UI as a desktop game-library client inspired by **GOG Galaxy 2.0's library experience**.

It should feel like a polished PC launcher:
- Dark, low-glare interface.
- A compact, persistent navigation rail/sidebar.
- Game-cover art as the primary visual content.
- Dense but readable layouts.
- Subtle borders, restrained shadows, and small controls.
- UI chrome should be quiet; content should visually dominate.
- Avoid the generic “admin dashboard” look.

This is a **visual direction**, not a literal GOG Galaxy reproduction. Use the overall layout language, density, contrast, and game-library browsing patterns as inspiration while keeping SAPIE's own identity.

SAPIE's UI should support its actual features: account, friends, online presence, friend requests, invites, and lobbies. Do not invent storefront, purchase, installation, or game-discovery functionality.

---

## 2. Overall Application Frame

### Desktop-first
Design primarily for a desktop window, approximately 1280×720 and above. The UI should scale down gracefully to smaller windows, but desktop is the primary target.

### Application frame
- Full-window app; avoid marketing-site layouts.
- Persistent left sidebar, approximately **164 px** wide at a 1440 px desktop baseline.
- Main content occupies all remaining width.
- Main content may scroll independently from the sidebar.
- Use a very subtle 1 px divider between sidebar and main workspace.
- Keep the top-level frame visually flat and cohesive, like a desktop client.

### Visual hierarchy
1. Game artwork / lobby / friend content.
2. Page title and active section.
3. Primary action.
4. Secondary controls, filters, status indicators.
5. Decorative UI details.

---

## 3. Color Palette

Use a restrained dark palette. Avoid pure black backgrounds and overly bright neon accents.

### Core colors

| Token | Hex | Usage |
|---|---|---|
| `--bg-app` | `#17191D` | Main application background |
| `--bg-sidebar` | `#14161A` | Sidebar background |
| `--bg-panel` | `#1D2025` | Panels, cards, dropdowns |
| `--bg-panel-hover` | `#252930` | Hovered cards / rows |
| `--bg-elevated` | `#292D34` | Popovers, menus, elevated UI |
| `--border-subtle` | `#2A2E35` | Hairline separators |
| `--border-strong` | `#383E47` | Stronger borders / focus containers |
| `--text-primary` | `#E6E8EB` | Main text |
| `--text-secondary` | `#A0A5AE` | Secondary text |
| `--text-muted` | `#969DA8` | Muted metadata with WCAG AA normal-text contrast on the dark surfaces |
| `--text-disabled` | `#555B65` | Disabled controls |
| `--accent` | `#B18AF0` | Primary accent; saturated violet |
| `--accent-hover` | `#D2B8FF` | Accent hover |
| `--accent-pressed` | `#A986E8` | Accent pressed |
| `--accent-soft` | `#342A46` | Accent tint / selected background |
| `--success` | `#73C991` | Online / success |
| `--warning` | `#E6B86C` | Warnings / away |
| `--danger` | `#E17B7B` | Errors / destructive actions |
| `--info` | `#82B8E8` | Informational status |

### Color rules
- Backgrounds should be dark gray, not absolute black.
- Accent color should be used sparingly for active navigation, focus, selected states, and primary actions.
- Do not turn every button purple.
- Online status should use green, but do not rely on color alone: include text or a status icon.
- Avoid gradients as a default. A subtle gradient may be used over artwork or in a special hero area, never as a general UI background.
- No glassmorphism-heavy styling.
- No large glowing neon outlines.

---

## 4. Typography

Use a modern, neutral sans-serif UI font. Prefer the platform's native UI font stack unless the project already includes a suitable font.

Canonical stack:
`Manrope, "Segoe UI", system-ui, -apple-system, sans-serif`

Use the bundled Manrope TTF for the native Rust launcher and IBM Plex Mono for machine values.
Do not introduce a different desktop font system; `design/identity.md` and `design/tokens.css`
are authoritative.

### Typography scale
- Page title: **20–24 px**, semibold.
- Section title: **15–17 px**, semibold.
- Card title: **13–14 px**, medium.
- Body text: **13–14 px**, regular.
- Sidebar labels: **12–13 px**.
- Metadata / status: **11–12 px**.
- Tiny icon labels: **10–11 px**, use sparingly.

Use modest font weights. Avoid oversized headings that make the app feel like a website landing page.

---

## 5. Sidebar

### Structure
The sidebar is fixed/persistent and contains these groups:

**Top / app area**
- Small SAPIE logo or icon.
- Optional compact profile/account affordance.
- Keep this area small; do not create a large branded banner.

**LIBRARY**
- Library / All Games (if a game collection view exists).
- Recent / Recently played (only if the data exists).
- Installed (only if SAPIE can actually determine this).
- Downloads (only if implemented).

**SAPIE**
- Friends.
- Requests / Pending (show a small count badge if there are pending requests).
- Lobbies.

**SYSTEM**
- Settings.
- About / Help, if implemented.

Do not display dead navigation entries. If a feature is not implemented, omit it rather than showing a disabled fake destination.

### Sidebar styling
- Width: 160–180 px.
- Background: `--bg-sidebar`.
- Right border: `1px solid --border-subtle`.
- Top padding: 12–16 px.
- Navigation rows: 30–34 px high.
- Horizontal padding: 10–12 px.
- Icon size: 14–16 px.
- Label size: 12–13 px.
- Muted section labels: uppercase, 10–11 px, medium weight, slightly increased letter spacing.
- Group spacing: 14–20 px.
- Keep icon and label aligned consistently.

### Navigation states
- Default: transparent background; muted text and icon.
- Hover: subtle `--bg-panel-hover`.
- Active: `--accent-soft` background, accent-colored icon, primary text.
- Active item should have a subtle rounded rectangle (4–6 px radius).
- Avoid thick left bars or large pills; selected state should be quiet.

---

## 6. Main Workspace Header / Toolbar

A compact toolbar spans the top of the main content.

### Layout
- Height: approximately 42–48 px.
- Left side: back/forward navigation if useful, then page context/title.
- Middle: page-specific filters, sorting, view controls.
- Right side: search, optional utility controls, account/avatar.
- Align controls vertically and keep them compact.

### Toolbar controls
- Icon buttons: approximately 28–32 px square.
- Small text buttons: 28–32 px high.
- Search: compact, around 160–220 px wide on desktop; may expand when focused.
- Filter controls should be simple dropdowns, not oversized form fields.
- Use small gaps (6–10 px) between controls.
- A 1 px border or subtle separator may divide toolbar from content.

### Interaction styling
- Default icon: `--text-secondary`.
- Hover: `--text-primary` with subtle panel background.
- Active/toggled filter: accent tint background.
- Focus: visible 1–2 px accent outline with a small offset.
- Disabled: `--text-disabled`.

---

## 7. Library View — Visual Reference Layout

The library is the main visual reference for the Galaxy-inspired look.

### Grid
- Main content starts approximately 8–12 px from the left edge of the content region.
- Use a responsive grid of cover art.
- Desktop target: around **5 columns** at 1280–1440 px main-window width, depending on sidebar and window size.
- Cards should preserve a portrait cover aspect ratio, approximately **2:3**.
- Gaps: 12–16 px horizontally and vertically.
- Cards should be large enough for cover artwork to be recognizable.
- Grid should fill the available width without stretching cover images.
- Use `object-fit: cover` for cover art.
- Keep all cards aligned to a consistent grid.

### Artwork
- Artwork is the main color and texture source.
- Do not place large labels, buttons, or overlays over the artwork by default.
- Avoid generic placeholder gradients where real cover artwork is available.
- For missing artwork, use a neutral dark placeholder with a small icon and title; do not invent fake cover art.
- Use a subtle 1 px border only if needed to distinguish the card from the background.
- Default card corners: 3–5 px; avoid excessively rounded cards.

### Card states
**Default**
- Artwork only, or artwork with a small unobtrusive title treatment where needed.
- No heavy shadow.

**Hover**
- Slightly brighten artwork.
- Subtle 1–2 px lift is acceptable, but keep motion restrained.
- Optional thin accent border.
- Show secondary information only on hover, such as title, status, or quick action.
- Do not cover the artwork with a large opaque overlay.

**Selected**
- Subtle accent border or accent-tinted outline.
- Selection must be clear without a large glow.

**Keyboard focus**
- Visible focus ring using accent color.

### Library toolbar
Possible controls, only when relevant and implemented:
- All games / category selector.
- Platform or source filter.
- Sort dropdown.
- Filter button.
- Grid/list toggle.
- Search.
- Compact settings/view-options button.

Keep controls small and horizontally aligned. Toolbar should not become a second sidebar.

---

## 8. SAPIE Friends View

Friends should feel like a launcher social panel, not a CRM/contact-management table.

### Layout
- Page title: “Friends”.
- Small primary action such as “Add friend”.
- Search/filter control near the top.
- Friends grouped by status where possible:
  - Online
  - Away
  - Offline
- If groups are empty, show a small empty state instead of a large dashboard card.

### Friend row
- Avatar: 32–40 px square or circle.
- Username: 13–14 px, medium.
- Status: 11–12 px muted.
- Online indicator: small dot plus textual status.
- Optional context menu: compact icon button.
- Row height: around 48–56 px.
- Hover background: `--bg-panel-hover`.
- Do not use large profile cards for every friend.

### Friend actions
Use compact menus or buttons:
- View profile/details, if implemented.
- Invite to lobby, where valid.
- Remove friend.
- Block/unblock, where supported.

Destructive actions should be visually separated and use `--danger` only for the destructive label/icon. Confirm actions that are irreversible.

---

## 9. Friend Requests

- Use a compact list of incoming/outgoing requests.
- Display avatar, username, and request direction/status.
- Accept should be the primary action.
- Decline/remove should be secondary.
- Avoid oversized cards.
- Pending count may appear in the sidebar as a small badge.
- Empty state: concise message and a small illustration/icon at most.

---

## 10. Lobbies

Lobbies should use a library-like browsing layout, with clear information hierarchy.

### Lobby list
Each lobby row/card should show:
- Lobby name or host.
- Current player count / capacity, if available.
- Joinability or privacy state, if available.
- Relevant game or session context, if SAPIE has that data.
- Join action, only when joining is valid.

Prefer compact cards or rows. Do not use giant full-width dashboard tiles.

### Lobby states
- Joinable: normal text with subtle success accent.
- Full: muted state, clearly marked full.
- Private / invite-only: privacy indicator.
- Loading: skeleton placeholders that match the final layout.
- Error: inline error with retry action.

### Lobby detail
If a detail view is needed, use:
- Header with lobby title and status.
- Player list.
- Small action area for join/leave/invite.
- Minimal panel borders and separators.
- Do not invent game-specific information SAPIE does not know.

---

## 11. Empty, Loading, and Error States

### Empty states
- Small icon or restrained illustration.
- Short title.
- One sentence explaining the situation.
- One relevant action, if applicable.
- Avoid huge empty-state panels occupying most of the screen.

### Loading
- Prefer skeletons that mimic the actual layout.
- Keep shimmer subtle or use static skeleton blocks.
- Avoid excessive animated loading effects.
- Loading should not shift the layout significantly.

### Errors
- Use inline errors near the affected content.
- Use `--danger` sparingly.
- Explain the issue in plain language.
- Include Retry only when retrying is meaningful.
- Do not show raw stack traces or technical server errors to normal users.

---

## 12. Components and Shape Language

### Radius
- Small controls: 4–6 px.
- Cards: 4–6 px.
- Popovers/dropdowns: 6 px.
- Dialogs: 8 px maximum unless existing design system requires otherwise.
- Avoid overly rounded “mobile app” pills.

### Borders
- Use 1 px low-contrast borders.
- Prefer separators over nested boxes.
- Avoid wrapping every section in a card.
- Do not use bright borders as decoration.

### Shadows
- Very subtle shadows only for menus, dialogs, and elevated popovers.
- Main page should not look like a stack of floating cards.

### Icons
- Use one consistent icon family already in the project.
- Default icon size: 14–16 px in sidebar and toolbar.
- Avoid mixing icon styles.
- Icons should not replace labels when the action is not obvious.

---

## 13. Motion

Use motion to communicate state, not decorate.

- Hover transitions: 120–180 ms.
- Menu/dialog transitions: 140–200 ms.
- Use ease-out for entering and ease-in for leaving.
- Avoid bouncing, spring-heavy animation, continuous animated backgrounds, and excessive scale transforms.
- Respect reduced-motion settings.
- Grid/card movement should not cause layout jitter.

---

## 14. Search, Filters, and Sorting

- Search field should blend into the toolbar.
- Search placeholder should be short and descriptive.
- Filters should use compact dropdowns.
- Active filters should be visibly indicated, preferably with an accent tint rather than a bright badge.
- Provide a clear reset action when filters are active.
- Search should not force a full-screen modal unless the existing app architecture calls for it.

---

## 15. Responsive Behavior

### Wide desktop
- Full sidebar.
- Main toolbar.
- 5–7 cover columns depending on width.
- Comfortable spacing.

### Standard desktop
- Full sidebar.
- 4–5 cover columns.
- Compact toolbar.

### Narrow window
- Reduce grid columns to 2–3.
- Sidebar may collapse to icon-only if necessary.
- Keep search and primary actions accessible.
- Avoid horizontal overflow.
- Do not let controls overlap.

### Mobile
SAPIE is primarily a desktop-style LAN application. If mobile support is provided:
- Convert sidebar into a drawer or bottom navigation.
- Use 2-column grid for library-like layouts.
- Keep friend/lobby rows touch-friendly.
- Do not simply shrink the desktop layout.

---

## 16. Accessibility

- Maintain readable contrast, especially muted labels.
- Do not convey online/offline, errors, or selection by color alone.
- All interactive controls must be keyboard reachable.
- Use clear focus outlines.
- Buttons must have accessible names.
- Images should have meaningful alt text where appropriate; decorative artwork can use empty alt text if the game title is already available nearby.
- Support reduced motion.
- Keep text readable; do not use tiny labels for critical actions.

---

## 17. Do Not

- Do not build a generic SaaS dashboard.
- Do not use bright white backgrounds.
- Do not use large gradient hero banners.
- Do not use giant rounded cards.
- Do not make every section a bordered card.
- Do not overuse accent purple.
- Do not use neon/glow effects.
- Do not use oversized typography.
- Do not add storefront/purchase/install UI unless those features actually exist.
- Do not create fake data that looks like real users or real online activity in production.
- Do not clutter the sidebar with unimplemented pages.
- Do not put every action directly on screen; use compact context menus when appropriate.
- Do not sacrifice usability for visual similarity.

---

## 18. Implementation Guidance for Agents

When implementing UI:
1. Inspect the existing client stack and component conventions before introducing new libraries.
2. Reuse existing components, styles, routing, and state-management patterns where possible.
3. Keep design tokens centralized.
4. Keep the sidebar and top toolbar consistent between views.
5. Build shared primitives for navigation rows, icon buttons, compact dropdowns, status indicators, avatars, friend rows, lobby rows, and cover cards.
6. Ensure each page uses the same spacing and typography rules.
7. Use real API data and actual SAPIE capabilities. Do not fabricate unsupported features.
8. Include loading, empty, error, hover, active, selected, and keyboard-focus states.
9. Verify layout at desktop widths and at a narrow window width.
10. Avoid broad rewrites when a targeted UI change is sufficient.

The final result should feel like a **quiet, polished PC game launcher**: content-heavy, dark, compact, game-art-first, and easy to navigate.


## Native Rust desktop implementation

The desktop launcher is implemented in Rust with Rune under `launcher/native`. It links
`launcher/core` directly and uses the platform file picker through `rfd`. Rune owns the native
window, layout, input, accessibility tree, image loading and headless PNG capture. It is not a Qt,
QML, Tauri, React or WebView application. The Rust UI palette is generated from
`design/tokens.css` by `tools/gen-rust-ui-tokens.py`; do not hand-edit generated colour values.
Use bundled Manrope for interface text and IBM Plex Mono for paths, IDs and other machine values.

The launcher keeps the existing dark, low-glare instrument-panel style. Do not add invented cover
art, sample friends, placeholder statistics, unsupported navigation or non-functional buttons.
Missing game artwork uses the deterministic monogram treatment described in
`design/identity.md`. Rune semantic roles and keyboard focus, native DPI scaling, window resizing, clear busy/error/offline
states and reduced-motion behavior are required for every new surface. Use Rune's `--snap` mode to
capture real UI scenes as PNGs in CI; do not replace a running UI with mockups.


## 19. Native desktop gaming experience

The latest desktop direction is a **console-grade, Home-first Rune gaming environment**, using the user's Playnite screenshots as interaction references only. Use the cover-grid browsing, compact filters, view
switching, selected-game hero and detail hierarchy as inspiration. Do not copy Playnite's logo,
wordmark, colours, icons, product copy or exact screen composition. SAPIE's identity remains
governed by \`design/identity.md\` and \`AGENTS-BRANDING.md\`.

### Home / gaming hub

- Home is the authenticated landing page. It should feel like entering a PC gaming environment, not an account dashboard.
- Lead with one featured game chosen from saved user activity: most recently launched when available, otherwise a deterministic game from the actual collection.
- Show a wide artwork-led feature, real title, actual readiness state and only actions that are valid for that game. Play is shown only when the executable and configured SAPIE library are present.
- Follow the feature with compact game shelves: Jump Back In (only games with saved last-played timestamps), Favorites (only saved favorites) and Your Games. Shelves contain real local records and link to the dedicated Library.
- When the collection is empty, show an intentional welcome state with Add Game and Library actions. Never populate the production UI with sample titles, invented artwork, player counts or activity.
- Use locally selected or verified cached artwork when available. Keep the deterministic AppID monogram and missing-art state as honest fallbacks.
- The feature and shelves should scale cleanly from the 860×560 minimum viewport through desktop sizes. Keep navigation, keyboard focus and reduced-motion behavior intact.

### Library landing page

- Home is the first authenticated destination: a gaming hub built around the user's actual collection. The dedicated Library remains the place for full collection browsing and management.
- Default to a responsive 2:3 cover grid. Aim for five columns around a 1280 px window and six at
  wider desktop sizes; reduce to three at the minimum supported width.
- Keep the top of the page compact: collection title and count, search and Add Game; a second
  control row contains All, Recently Played, Favorites and Installed filters, sorting and Grid/List.
- Cover tiles show artwork first, then the actual executable-derived game name, install state and
  favorite state. Selecting a tile keeps the collection in view and opens a compact inspector to
  its right.
- The inspector shows the selected cover, title, executable path, install/launch state, App ID and
  last-launched state. Play appears only when the executable and configured SAPIE library are present.
  Favorite and Game details remain secondary actions.
- Closing the inspector returns the grid to full width. List mode uses the same selection and
  inspector behavior while keeping artwork and real facts in denser rows.
- Game details opens a separate full page with the large 2:3 poster, title, installation facts,
  detected interfaces, launch options, repair, restore and other management actions.

### Artwork and metadata

- A user may choose a local PNG, JPEG, WebP, BMP or GIF cover image from the native file picker.
  Persist only its canonical local path in the game record; do not move or modify the user's file.
- Verified remote artwork may be downloaded into SAPIE's per-user disk cache. It must never overwrite a user-selected local cover; use remote artwork only when local artwork is absent.
- Limit the selected image file to 32 MiB. If the file is removed, unavailable or unsupported, fall
  back to the exact deterministic AppID monogram when a real App ID exists.
- If no cover and no App ID exist, show a neutral missing-art surface and an explicit prompt. Never
  derive a pseudo-AppID from the executable name.
- Remote metadata must come only from the credential-free public providers documented in `docs/METADATA.md` once implemented. Never embed API keys, OAuth secrets or provider credentials in a distributed client.
- Metadata fields are optional. Display only values actually returned by a provider or saved by SAPIE; never fabricate descriptions, genres, ratings, playtime, players or compatibility claims.
- Preserve provider attribution, licensing information and source identifiers. Keep cached metadata and artwork usable offline.
- Keep the user's cover path separate from SAPIE's DLL backup/restore paths. Changing artwork must
  never touch a game installation.

The target is a premium PC gaming environment: Home and the game library dominate; social, settings,
activity and diagnostics remain available but visually secondary. It must still feel like SAPIE,
not a Playnite reskin or a generic work dashboard.


## SAPIE launcher refresh override (2026-12)

The following direction overrides the older left-sidebar and lavender-accent guidance above for the Rune-native launcher:

- Use a compact top navigation with a SAPIE menu, Home, Library, Social menu, a single Preview indicator, notifications and account menu. Do not render a persistent left sidebar.
- Use `#0B0C10` for the app background, `#151821` for panels, `#8B5CF6` for the accent, and `#9CA3AF` for secondary and muted text. Keep borders quiet and focus rings explicit.
- Keep Settings, Logs and social surfaces at a readable maximum width of 760px. Prefer label/value rows, hairline dividers and compact controls.
- Library list rows are compact, left-aligned and keyboard accessible. The full row opens details; row actions remain individually operable.
- The login surface uses an original, repository-bundled high-resolution illustration. Do not copy game art, third-party logos or the external reference photograph.
- Game detail heroes may use a full-bleed game artwork crop with a dark lower fade. Never invent metadata such as ratings, years or screenshots when a provider has not supplied it.
- SAPIE is not a game downloader. For a game that has no executable or is not configured, offer an honest locate/configure path rather than a fabricated installer action.
- Keep all existing Rune-native command wiring and behavior. This is a presentation refresh, not a frontend framework migration.


## 20. Figma Library reference override (2026-12-23)

The read-only Figma artboard `SAPIE — Library` (file `LMjZzbroujtuLCQOXdf7Sv`, node `1:2`)
is the visual reference for the Rune desktop shell and Library. It overrides the older launcher
surface palette and geometry above where they differ. Do not edit the Figma file.

- App background `#0D0A0B`, panel `#171214`, primary text `#F7F3F0`, secondary text
  `#B5ACA8`, muted text `#8E8480`, quiet borders, and green ready state `#3DD68C`.
- Render the Nested brand mark as pure white (`#FFFFFF`) in the desktop shell. Do not reintroduce lavender/violet logo fills or accent surfaces.
- Keep the floating top navigation 78 px high. The brand, Home/Library/Social navigation,
  Server, Downloads, Add game, notifications and account controls use compact rounded pills.
- Library content uses 28 px desktop side padding, a 30 px collection heading, a 288×34 search
  field, 30 px filter/sort/view pills, and a content-led cover grid.
- At 1280 px the grid has five columns with 20 px horizontal gaps. Use six columns on wider
  desktops and three at the minimum supported launcher width. Figma cover surfaces are 3:4
  (width:height) with 14 px corners.
- Cards place the real install/readiness status at the lower edge of the cover and keep the
  favorite action at the upper-right. The title sits below the artwork.
- Figma artwork, example account labels, game counts and playtime are not production data.
  Never bundle the mockup's game art or hardcode its example records. Use user-selected local
  covers, saved favorite/last-played/install state, and verified provider metadata only.
  Playtime remains absent until duration tracking exists.
- Preserve Rune as the only native UI framework, the approved SAPIE mark, bundled Manrope and
  IBM Plex Mono fonts, keyboard and controller navigation, accessibility, real actions, and
  loading/empty/error/offline states. Do not add a webview or a second UI toolkit.
