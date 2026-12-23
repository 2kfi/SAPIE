# SAPIE mark candidates

These are direction studies, not final art. The owner selected candidate A (Nested) on 2026-12-19.
The overall G1 gate remains open pending review of the running Rune UI and interaction evidence, so
nothing here is yet treated as final shipped artwork. See `plan.md` 13.2.2 and `design/identity.md`.

## Directions

All three keep the fixed concept: one rounded-square field, one keyhole cut, one play triangle. They
differ only in treatment.

| File | Treatment | Reason |
| --- | --- | --- |
| `mark-directions/candidate-a-nested.svg` | Solid white field, transparent keyhole cutout, white play triangle | The selected Nested geometry remains clear at small sizes; the Rune shell uses its white treatment. |
| `mark-directions/candidate-b-outline.svg` | Outlined field and keyhole, solid triangle | Lighter and more technical, stronger at 512px, weaker at 16px. |
| `mark-directions/candidate-c-inverted.svg` | Dark field, violet keyhole, dark triangle cut | Inverts the accent so the keyhole carries the mark. |

## Provisional assets

`design/mark.svg`, `design/app-icon.svg`, `design/wordmark.svg`, `design/tray.svg` and the exports in
this folder use direction A as a stand-in. They are provisional pending G1. Do not treat them as
approved identity.

Exports: `sapie-mark-16.svg`, `sapie-mark-22.svg`, `sapie-mark-32.svg`, `sapie-mark-48.svg`,
`sapie-mark-64.svg`, `sapie-mark-128.svg`, `sapie-mark-256.svg`, `sapie-mark-512.svg`.

Every export shares `viewBox="0 0 64 64"`. The pixel size is the `width` and `height` attribute.

## Monogram

`tools/gen-monogram.py APPID` prints a deterministic geometry tile as SVG. The same appid always
produces the same bytes. No font, no network, no invented cover art. Run
`tools/gen-monogram.py --self-test` for the stability check.

## Colour and type

The Nested mark is white (`#FFFFFF`) in the Rune shell and wordmark. Surface colors come from
`design/tokens.css`; no legacy lavender fill is used in the desktop UI. No gradient, glow, glass or
ember. The owner selected Manrope weight 700 for the wordmark. The former ExtraBold wording is
superseded by the defined 400/500/600/700 type scale.
