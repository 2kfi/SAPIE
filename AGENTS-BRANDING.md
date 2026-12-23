# AGENTS-BRANDING.md — SAPIE Brand Identity & Creative Direction

This guide defines the **brand identity, voice, and visual personality** for **SAPIE** (`2kfi/SAPIE`). Use this alongside `AGENTS.md` (which covers UI tokens and component implementation) whenever writing copy, designing marketing/launch assets, or creating new product surfaces.

---

## 1. Brand Positioning

**SAPIE** is a fast, local-first PC game launcher and self-hosted library manager built in Rust. It bridges personal game collections, self-hosted package servers, and peer-to-peer co-op lobbies without bloat or ad-heavy storefront clutter.

- **Personality**: Confident, cinematic, tactile, and direct.
- **Core Promise**: Your games, your server, your library—presented with cinema-grade clarity.

---

## 2. Brand Name & Wordmark

- Always write the product name in all-caps: **SAPIE**.
- When paired with the mark in the header or splash screens, use **Plus Jakarta Sans** (`font-display`), **700 Bold**, uppercase, with `tracking-wider`.
- Project / developer attribution: `2kfi/SAPIE` or `SAPIE Rust core`.

---

## 3. Logo & Mark Usage

SAPIE's primary mark is the **Keyhole-Play** symbol: a keyhole silhouette housing a centered play triangle, representing *owned access + instant launch*.

- **Standard Badge**: Ivory (`#F7F3F0`) rounded-square container (`rounded-md`) with Cinema (`#0D0A0B`) mark cutout.
- **Clear Space**: Maintain at least 25% of the badge width as clear space on all sides.
- **Never**:
  - Replace the keyhole-play SVG with a generic key, padlock, gamepad, or shield icon.
  - Stretch, rotate, or add neon drop shadows to the mark.
  - Recolor the badge with purple, rainbow, or multi-stop gradients.

```svg
<svg viewBox="0 0 24 24" fill="currentColor" aria-hidden="true">
  <path fill-rule="evenodd" clip-rule="evenodd" d="M12 3a5.5 5.5 0 0 0-3.2 9.97L7.3 21h9.4l-1.5-8.03A5.5 5.5 0 0 0 12 3Zm-1.35 3.65a.6.6 0 0 1 .9-.52l3.1 1.85a.6.6 0 0 1 0 1.04l-3.1 1.85a.6.6 0 0 1-.9-.52V6.65Z" />
</svg>
```

---

## 4. Color Personality (Adaptive Cinema)

The brand palette is intentionally restrained so official game artwork provides the emotional color:

- **Cinema Charcoal (`#0D0A0B` / `#171214`)**: Warm, dark theater ground—never cold blue-black or sterile pure `#000000` everywhere.
- **Warm Ivory (`#F7F3F0`)**: Crisp, tactile primary ink and high-contrast action pills (`Play`, active tabs).
- **Cinema Crimson (`#E5484D`)**: Used sparingly as a signature accent—server indicators, active highlights, and subtle brand energy.
- **Functional Signals**: Mint (`#3DD68C`) for *Ready / Verified / Online*; Amber (`#F59E0B`) for *Not installed / Pending*.
- **Retired Palette**: Generic purple/violet (`#8B5CF6`, `#7C3AED`) is **permanently deprecated** and must never appear in SAPIE branding.

---

## 5. Typography Voice

- **Headlines (`Plus Jakarta Sans`)**: Tight tracking (`tracking-tight`), bold geometric confidence.
- **UI & Descriptions (`Inter`)**: Neutral, highly legible, sentence-case microcopy.
- **Technical Metadata (`JetBrains Mono`)**: Used for App IDs, SHA-256 hashes, file sizes, transfer speeds, and version tags—reinforcing SAPIE's Rust-powered precision.

---

## 6. Voice & Microcopy Guidelines

- **Short and plain-spoken.** Say `Ready to play` instead of `Installation Verified & Ready for Launch`.
- **Action-first CTAs.** Use crisp verbs: `Play`, `Install`, `Add game`, `Create lobby`, `Open folder`.
- **No hype or filler.** Let the game's title, artwork, and Metacritic score speak for themselves.
- **Honest system states.** Surface exact numbers (`18.4 hrs`, `16.2 GB`, `46%`, `App ID 42680`) with `tabular-nums` so everything aligns cleanly.

---

## 7. Imagery & Game Artwork

- **Official Key Art Only**: Always use authentic vertical posters (`3:4`) for shelves/grids and wide hero banners (`16:9`) for featured views and detail headers.
- **Atmospheric Integration**: Blend hero art into `#0D0A0B` or `#171214` using smooth multi-stop gradients—never hard rectangular cutoffs on hero sections.
- **Zero Cropping of Collections**: Never drop or hide games from a user's library view to simplify a layout.
