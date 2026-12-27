# AGENTS.md — SAPIE UI & Design Guidelines

This document defines the visual language, design tokens, layout architecture, and component rules for **SAPIE** (`2kfi/SAPIE`). Any AI agent or developer generating or modifying UI screens must follow this specification strictly.

---

## 1. Design Philosophy: Adaptive Cinema

SAPIE uses the **Adaptive Cinema** dark theme: a warm, theater-inspired charcoal canvas that lets official game key art take center stage, paired with high-contrast ivory primary actions and restrained crimson accents.

- **No generic neon purple.** Never use purple/violet gradients, glowing purple borders, or purple primary buttons.
- **Borderless or hairline-framed surfaces.** Rely on tonal elevation (`cinema` → `cinema-surface` → `cinema-elevated`) and subtle `1px` translucent borders (`cinema-border`), never heavy drop shadows or thick outlines.
- **Art-first hierarchy.** Game covers and hero banners carry the color; UI chrome stays neutral, crisp, and unobtrusive.

---

## 2. Color Tokens

Always configure these exact tokens (e.g., in `tailwind.config` or CSS variables) with `<html class="dark">`:

| Token | Value | Usage |
| :--- | :--- | :--- |
| `cinema` | `#0D0A0B` | Primary page background |
| `cinema-surface` | `#171214` | Cards, panels, inspector drawer, table containers |
| `cinema-elevated` | `#211A1D` | Nested stat tiles, secondary buttons, hover states |
| `cinema-glass` | `rgba(23, 18, 20, 0.72)` | Floating header pills & overlay badges (`backdrop-blur-md`) |
| `cinema-border` | `rgba(255, 255, 255, 0.10)` | Hairline borders on pills, cards, and dividers |
| `ivory` | `#F7F3F0` | Primary text, active nav pills, primary CTA button fill |
| `on-accent` | `#0D0A0B` | Text and icon ink on ivory-filled primary buttons and selected pills |
| `ivory-muted` | `#B5ACA8` | Secondary copy, descriptions, inactive nav labels |
| `ivory-dim` | `#8E8480` | Metadata labels, table headers, muted timestamps (≥ 4.5:1 contrast) |
| `crimson` | `#E5484D` | Brand accent, destructive actions, active highlights |
| `crimson-light` | `#FF9EA2` | Crimson icon/text accents on dark surfaces |
| `crimson-soft` | `rgba(229, 72, 77, 0.18)` | Soft crimson badge backgrounds |
| `mint` | `#3DD68C` | Ready / Installed / Online / Favorable score indicators |
| `amber` | `#F59E0B` | Not installed / Pending / Warning indicators |

```js
// Tailwind config reference
colors: {
  cinema: '#0D0A0B',
  'cinema-surface': '#171214',
  'cinema-elevated': '#211A1D',
  'cinema-glass': 'rgba(23, 18, 20, 0.72)',
  'cinema-border': 'rgba(255, 255, 255, 0.10)',
  ivory: '#F7F3F0',
  'ivory-muted': '#B5ACA8',
  'ivory-dim': '#8E8480',
  crimson: '#E5484D',
  'crimson-light': '#FF9EA2',
  'crimson-soft': 'rgba(229, 72, 77, 0.18)',
  mint: '#3DD68C',
  amber: '#F59E0B',
}
```

---

### Button contrast (required)

- Any primary button or selected control with an ivory fill (`#F7F3F0`) must use dark `on-accent` ink (`#0D0A0B`) for every text label and foreground glyph.
- This pairing applies in default, hover, pressed, and selected states. Never put white or ivory text on an ivory surface.
- Secondary buttons on dark cinema surfaces use ivory/primary text. Destructive actions use the danger token with a transparent or dark surface.
- In the Rune app, use `tokens::on_accent()` for ivory surfaces and keep the shared `button_label_color(primary)` mapping in use. Do not hardcode white/dark values per button.

---

## 3. Typography & Numbers

- **Display (`font-display`)**: `"Plus Jakarta Sans", sans-serif` (`600`, `700`, `800`) — page titles, game titles, section headers, primary CTA labels.
- **Body (`font-sans`)**: `"Inter", sans-serif` (`400`, `500`, `600`) — descriptions, navigation, body copy.
- **Monospace (`font-mono`)**: `"JetBrains Mono", monospace` (`400`, `500`) — App IDs, file sizes, percentages, table headers, technical tags, logs.
- **Numeric alignment**: Always apply `tabular-nums` to playtimes, scores, percentages, counts, App IDs, and disk sizes.

---

## 4. Brand Mark (Required SVG)

Always use the official **SAPIE keyhole-with-play-triangle** SVG inside an `ivory` rounded-md badge (`w-5 h-5 rounded-md bg-ivory text-cinema`). Never substitute a generic key, lock, or shield icon.

```html
<span class="w-5 h-5 rounded-md bg-ivory text-cinema flex items-center justify-center shrink-0">
  <svg viewBox="0 0 24 24" class="w-3.5 h-3.5" fill="currentColor" aria-hidden="true">
    <path fill-rule="evenodd" clip-rule="evenodd" d="M12 3a5.5 5.5 0 0 0-3.2 9.97L7.3 21h9.4l-1.5-8.03A5.5 5.5 0 0 0 12 3Zm-1.35 3.65a.6.6 0 0 1 .9-.52l3.1 1.85a.6.6 0 0 1 0 1.04l-3.1 1.85a.6.6 0 0 1-.9-.52V6.65Z" />
  </svg>
</span>
```

---

## 5. Shared App-Shell & Top Bar

Every desktop screen uses a `max-w-[1280px] mx-auto px-7` container with the **Floating Pill Header**:

- **Left Cluster**:
  - `SAPIE` dropdown pill (official SVG mark + `SAPIE` + chevron).
  - Segmented navigation pill (`Home`, `Library`, `Social` dropdown). Active tab uses `bg-ivory text-cinema font-semibold`.
- **Right Cluster**:
  - `Server` pill (crimson-light `dns` icon + count badge) — always lives in the top bar.
  - `Downloads` pill (mint `downloading` icon + live `%` badge) — always lives in the top bar.
  - `Add game` pill (`add` icon).
  - `Notifications` circular icon button.
  - User pill (`2K` ivory avatar + `2kfi`).
- **Hero-Backed Screens** (Home, Game Details): Float the header over the hero with a top-edge dark scrim (`bg-gradient-to-b from-cinema/90 via-cinema/45 to-transparent`) so header pills remain readable.

---

## 6. Core Component Standards

### Game Artwork & Grids
- **Posters**: Use `aspect-[3/4]` (`rounded-2xl overflow-hidden`) with `object-cover` and a subtle bottom gradient scrim (`from-cinema/95 via-transparent to-transparent`) for status & playtime overlays.
- **Heroes**: Use `aspect-video` or full-bleed hero banners (`16:9`) with smooth multi-stop gradients fading seamlessly into `cinema` (`#0D0A0B`) or `cinema-surface` (`#171214`).
- **Completeness**: Never omit or truncate games from a collection view to save space. Show the full set cleanly.

### Critic Score Meter (No 5-Star Ratings)
- **Never** render 5-star rating rows for game reviews.
- Always use the **Critic Score** card/bar:
  - `Metacritic` monospace pill + qualitative label (e.g., `Generally Favorable` in `text-mint`) on the left.
  - Numeric score (`88 / 100` in `font-display font-bold tabular-nums`) on the right.
  - Horizontal `h-1.5` progress bar (`bg-cinema` track, `bg-mint` or `bg-amber` fill).

### Library Views
- **Grid View**: 5-column poster grid (`lg:grid-cols-5`) on full Library; 3-column poster grid (`lg:grid-cols-8` / `grid-cols-3`) when paired with the Inspector.
- **Selected Inspector Drawer**: `lg:col-span-4` sticky card (`bg-cinema-surface border border-cinema-border rounded-2xl overflow-hidden`) featuring a full-bleed `h-48` hero header, 3-column quick stats (`Playtime`, `Last Played`, `Disk Size`), Critic Score bar, genre/App ID pills, and primary `Play` (ivory pill) + `Details` + `Folder` + `More` actions.
- **List View**: Structured table inside `rounded-2xl bg-cinema-surface border border-cinema-border` with `TITLE`, `PLAYTIME`, `STORAGE`, and `STATUS & ACTION` columns. Keep primary `Play` / `Install` actions visible at rest (never `opacity-0` until hover).

## UI Craft, Layout & Anti-Slop Rules

- **Visual hierarchy first:** Surface the single primary metric, title, or state before secondary metadata.
- **8-point spacing grid:** Use consistent 8px spacing multiples across sections, cards, and toolbars. Never mix arbitrary gaps (e.g., 32px in one panel and 8px in an adjacent panel).
- **Constrained type scale:** Limit views to ~4 intentional font sizes rather than scattering ad-hoc sizes, weights, and colors.
- **Restrained color & depth:** Avoid default/generic purple gradients and loud chrome. Use neutral surfaces with intentional accents, subtle ambient lighting, full-bleed hero media where appropriate, and translucent layered surfaces for overlaid details.
- **No filler or duplicated chrome:** Omit oversized welcome banners and cut redundant KPI rows when the same metric is already prominently visible in the main view.
- **Action placement & clarity:** Keep primary actions accessible near the top of the view. Use hover labels to clarify context where helpful (e.g., specifying which month/item an action applies to).
- **Grouping & navigation:** Group related cards together and give distinct categories their own breathing room. Prefer lighter top navigation over heavy sidebars where it simplifies hierarchy and reclaims space.
- **Data polish:** Include meaningful detail in charts/graphs, visually stack grouped cards when helpful, and use recognizable logos/icons instead of generic placeholders.

## Motion & Micro-Interaction Guidelines

- **Button press feedback:** Scale buttons down slightly on press and bounce back smoothly on release.
- **Sliding tab indicator:** Animate the active tab highlight across tabs instead of snapping.
- **Animated number counters:** Count numbers up/down smoothly when values change instead of jumping instantaneously.
- **Origin-anchored expansion:** Expand cards/panels from their original position so users retain spatial context.
- **Pointer polish (subtle, desktop):** Use subtle magnetic pull on key CTAs and soft cursor-tracking spotlight glows on cards where it fits the native/desktop feel.
- **Icon morphing:** Smoothly transition icons between states (e.g., menu ↔ close, play ↔ pause, plus ↔ check) instead of hard-swapping.
- **Expanding icon buttons:** Reveal labels smoothly on hover for compact icon-only action buttons.
- **Directional slide transitions:** Match motion to navigation direction—forward enters from the right, back enters from the left.
- **Animated sorting & reflow:** Animate items moving to their new positions when sorting or filtering lists.
- **Fluid drag-and-drop:** Shift surrounding items smoothly out of the way while dragging.
- **Interruptible animations:** Ensure transitions can reverse cleanly mid-flight when user input changes direction.
- **Animated undo:** Animate removed items out, and animate them back into their exact previous slot when undone.

---

## 7. Anti-Patterns (Avoid)

- Do **not** use purple/violet accents, gradients, or buttons.
- Do **not** put `Server` or `Downloads` in a separate bottom dock on Home; they belong in the top bar.
- Do **not** use 5-star rating icons; use the Critic Score meter bar.
- Do **not** place text directly over bright `<img>` areas without a dark gradient scrim (`from-cinema/95` or `bg-black/60`).
- Do **not** use placeholder grey boxes when real game artwork is available.
