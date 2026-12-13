; The title screen's variables.
TLEVEL  ds 1                    ; the level chosen: 0 easy, 1 normal, 2 hard
TPIC    ds 1                    ; the picture chosen: 0 scanlines, 1 solid
TSEL    ds 1                    ; the line the stick is on: 0 the level, 1 the picture
TTD     ds 1                    ; text to draw, a bit a piece
TX      ds 1                    ; the next tile of the picture to draw. TY = TITLE_TILE_ROWS: done
TY      ds 1
TSRC    ds 2                    ; and where it is in ROM
