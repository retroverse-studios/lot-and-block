; The title screen's variables.
TV                              ; the choices, a line each, from the top:
TLEVEL  ds 1                    ; the level: 0 easy, 1 normal, 2 hard
TTERM   ds 1                    ; how long the game is: 0 to 3, 10, 25, 50 or 99 years
TFOC    ds 1                    ; the focus: 0 money, 1 learning, 2 leisure, 3 all round
TLAND   ds 1                    ; the land, 0 to NLANDS-1: the last is RANDOM. NLANDS: the land numbered TNUM
TPIC    ds 1                    ; the picture: 0 scanlines, 1 solid
TRND    ds 2                    ; frames the title has been up: the number a RANDOM land is drawn from
TSEL    ds 1                    ; the line the stick is on, 0 to 4
TTD     ds 1                    ; the choices to draw, a bit a line,
TNM     ds 1                    ; and the lines' names
TSUN    ds 2                    ; where the picture's colours are in ROM: a row each
TNUM    ds 1                    ; the land's number, 0 to 255, when TLAND is NLANDS
TRPT    ds 1                    ; frames the stick has been held on the number: it runs when held
TSTR    ds 12                   ; the number's line of text
