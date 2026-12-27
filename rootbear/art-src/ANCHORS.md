# Root Bear 240x240 anchors

All origins are the top-left of the sprite on the 240x240 screen. y grows downward.
Screen bands: HUD y=0..27, playfield y=28..207, status line y=208..239.
Counter top is y=196. Glass bottoms sit on the counter (bottom row of the glass canvas = y=196).

## Play scene (layout_play.png)

| Item | Origin (x, y) | Notes |
|---|---|---|
| bear (all 8 moods) | (-17, 54) | common frame 120x154; bottom row on y=207. Neutral's head centre is at screen x=38.5, same as the old 96x112 neutral at (-6, 96). Rage's left rage-lines run off the left edge (screen x down to -14). |
| pint glass | (113, 89) | 64x108; centre x=145; bottom row on counter top y=196 |
| goal_0 / goal_1 | (113, 131) | 64x5, so the dash rows sit on screen y=132..134; goal row y=133, 70% of the pint interior measured up from the bottom |
| bear_arm | (87, 114) | fingertip at (113, 133), touching the pint's left outline at the goal row. Arm bottom is y=185, about 10 px above the counter, because the arm sprite is short |
| tap_00 | (96, 28) | 84x80, just under the HUD |
| tap spout tip | (145.5, 103) | canvas point (49.5, 75) on the tap; directly above the glass centre |
| stream | (139, 104) | 12x64, centred on the glass centre x=145; runs from y=104 down to y=144, the top of the foam |

Other glasses use the same bottom (y=196) and the same centre x=145:
- highball 52x120: origin (119, 77)
- shot 56x72: origin (117, 125)
- pitcher 72x120: origin (109, 77)

For those, recompute the tap x so the spout tip stays over the glass centre, and the stream x to match.

## Beer and foam (firmware drawing, not stored in the sprites)

Draw order inside a glass:
1. The fill mask as solid white (empty glass).
2. Beer inside the fill mask, from the beer surface row down to interior_bottom. Beer is a 2x2 checker: black where (screen_x + screen_y) is even, white otherwise. A solid black beer hides the goal line and reads as a hole, so use the checker. A 25% ordered pattern also works, but the checker is closer to the reference dither.
3. Foam: a solid white band, 6 px tall, inside the fill mask, sitting on the beer surface.
4. The outline layer on top.
5. The rim layer when the glass is not overflowing, otherwise the overflow layer.
6. Goal line on top of the glass contents. It is black dashes with a 1 px white border, so it reads on white glass, checker beer and foam. Alternate goal_0 and goal_1 to shimmer.

The stream is drawn before the tap, so the spout covers the top of the stream. Clip the stream at the foam surface.

Perfect pour: draw perfect.png over the playfield, then redraw the glass and its contents on top. The cheering bear overlaps the left ~15 px of the pint (screen x=113..127). Nothing was erased from perfect.png, because erasing that rectangle would cut the bear's arm and body.

## HUD

- digits.png is 176x24, 11 glyphs, 16 px stride, order 0 1 2 3 4 5 6 7 8 9 $.
- Glyph i is at x = i*16. Each glyph is white with a 1 px black outline, centred in its 16x24 cell, inside a 1 px margin. The content box is 14x22.
- One scale is used for every glyph, limited by the widest glyph (14 px). Digit heights come out about 17 px, and $ about 19 px.
- TIPS: "$" + amount at (4, 2).
- TIME: right aligned, ending at x=236, y=2. "60" starts at x=204.
- Status line y=208..239 is the background as drawn; leave it for firmware text.

## glass_masks.json

Per glass:
- canvas: [w, h]
- interior_top, interior_bottom: first and last fill-mask rows
- rim_top, rim_bottom, rim_center_y
- rows: one entry per canvas row, [left, right] interior x from the fill mask, or null if that row has no interior

Beer and foam are clipped to these spans.

## Wipe

wipe_00..wipe_07 are opaque 240x240 frames of a foam edge rising from the bottom. Above the foam edge is black; below it is white, with bubbles just under the edge.

Play them in order, about 60-80 ms each:
- frame 0: only the tops of the foam peek in at rows 236..239, almost all black
- frames 1..6: the edge rises, slowly at first and faster later (ease-in)
- frame 7: fully white

To wipe back, play them in reverse.

## Bear frame

All 8 bear sprites share a 120x154 RGBA canvas. The body bottom is the canvas bottom.
The shared scale is 0.305882 destination px per sheet px, chosen so new neutral's outer ear-to-ear width matches the old neutral (82 px, including the 2 px outline).
nervous2 comes from raw/bear_nervous2_v3.png, normalised to the sheet by ear-to-ear span (255/585).
Screen anchor (-17, 54) is also stored in art-src/bear_anchor.json, which the layout compositor reads.

At this size, meh, perfect and nervous overlap the pointing arm (arm left edge about x=87). None of the moods reach the pint (x>=113). The arm and glass were not moved.
