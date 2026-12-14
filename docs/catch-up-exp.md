# Catch-up EXP buff (id 188)

The 500x server gives characters further behind in the reset ranking more normal EXP
(server repo, `CatchUpExperiencePlugIn`). While a character gets this bonus, the server shows
a display-only buff with id **188** and the tooltip line `Catch-up EXP: +NN%` (packet 0xD7).

Client side, all data only (no new code path):

- Icon: cell 27 (188 - 161) of the third icon sheet, a gold arrow made from the Party EXP icon (112) with the hue
  moved to gold. Files: `Interface/BuffDetails/newui_statusicon3.OZJ` (1x, 24-byte OZJ header kept),
  `Interface@2x/BuffDetails/newui_statusicon3.png`, `Interface@4x/BuffDetails/newui_statusicon3.png`.
- Name and description: one record for buff 188 in each `BuffEffect_<lang>.bmd`
  (Eng, Por, Spn; English text). Without a record the client does not show the buff at all.
- `EFFECT_CATCH_UP_EXP = 188` in `eBuffState` (`_enum.h`).

The buff has no power-ups on the server, so it never changes any stat or the EXP formula.
