; The title screen's variables.
TLEVEL  ds 1                    ; the level chosen: 0 easy, 1 normal, 2 hard
TPIC    ds 1                    ; the picture chosen: 0 scanlines, 1 solid
TLAND   ds 1                    ; the land chosen, 0 to NLANDS-1: the last is RANDOM. NLANDS: the land numbered TNUM
TRND    ds 2                    ; frames the title has been up: the number a RANDOM land is drawn from
TFOC    ds 1                    ; the focus chosen: 0 money, 1 learning, 2 leisure, 3 all round
TSEL    ds 1                    ; the line the stick is on: 0 the level, 1 the focus, 2 the land, 3 the picture
TTD     ds 1                    ; text to draw, a bit a piece
TX      ds 1                    ; the next tile of the picture to draw. TY = TITLE_TILE_ROWS: done
TY      ds 1
TSRC    ds 2                    ; and where it is in ROM
TNUM    ds 1                    ; the land's number, 0 to 255, when TLAND is NLANDS
TRPT    ds 1                    ; frames the stick has been held on the number: it runs when held
TSTR    ds 12                   ; the number's line of text
