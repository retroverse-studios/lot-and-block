; Block's variables. The zero page is nearly full: a few short-lived ones
; use the kit's scratch bytes, which nothing else touches while they live.
Q_SIZE  = 6
TOOL    ds 1                    ; the tool chosen, 0 to NTOOLS-1
BX      ds 1                    ; the block shown, 0-2 each way
BY      ds 1
CX      ds 1                    ; the cursor's lot in it, 0-11 and 0-7
CY      ds 1
OX      ds 1                    ; where the cursor was
OY      ds 1
FLIP    = t0                    ; not 0: this move went to another block
CARD    ds 1                    ; not 0: the report card is shown. 1 on: its next piece to draw, and 1
DX      ds 1                    ; drawing the whole block: the next lot. DY = 8: done
DY      ds 1
QN      ds 1                    ; lots waiting to be drawn again
QX      ds Q_SIZE
QY      ds Q_SIZE
TD      ds 1                    ; text to draw: bit 0 the tool, 1 the funds, 2 the lot or the year's news,
                                ; 3 the needs, 4 the news' second half, 5 the people, 6 the tune's next note
BLINK   ds 1                    ; the cursor's frame shows while bit 4 is 0
RPT     ds 1                    ; frames until a held stick moves again
FDOWN   ds 1                    ; fire: 0 up, 1 held, 2 held and it has changed the tool, so letting go builds nothing
J1      ds 1                    ; the second stick last frame, 1 = pushed: bit 7 fire, 3 right, 2 left, 1 down, 0 up
SND     ds 1                    ; frames of sound left
WX      ds 1                    ; a lot in the world
WY      ds 1
MASK    = pSL                   ; a road's neighbours, while its lot is drawn
PX      = pDL                   ; the lot being drawn
PY      = pDH
; The rules' variables: the block's room shows some of them.
SIMZP
SLOT    ds 1                    ; the lot being looked at, then its luck
ZK      = pSL                   ; its kind: 0 house, 2 shop, 4 works
LVL     = pSH                   ; its size, 0-3
ACC     = t0                    ; not 0: a road is beside it
DIRT    = mb                    ; not 0: a built works is beside it
RND     ds 1                    ; chance
SWX     ds 1                    ; the next lot to look at, in the world
SWY     ds 1
MON     ds 1                    ; the month of the year, 0-11: a pass over the world is a month
YEAR    ds 1
CNT     ds 6                    ; this pass's count of sizes: houses, shops, works, 16 bits each
CSTN    ds 1                    ; and of power stations,
CROAD   ds 2                    ; road lots
CPARK   ds 1                    ; and parks
CROOM   ds 1                    ; not 0: this pass saw a house lot below the largest size
POP     ds 2                    ; the last pass's counts
SHOPS   ds 2
WORKS   ds 2
STN     ds 1
WANT    ds 3                    ; not 0: the town wants more houses, shops, works
POWOK   ds 1                    ; not 0: the power stations can serve the town
FUNDS   ds 2                    ; money, 0 to MAX_FUNDS
RATE    ds 1                    ; the rate of tax, 0-9
DEBT    ds 1                    ; year ends running that the town could not pay. 2: bankrupt
NET     ds 2                    ; the last year's tax less upkeep, without its sign
NETS    ds 1                    ; and its sign: not 0 is a loss
MSG     ds 1                    ; frames the year's news still shows
FLD     ds 1                    ; this year's flood: 0 none, 1 a flood, 2 a big one
SIMZP_END
DIG     ds 4                    ; a number as characters
SPEED   ds 1                    ; the fewest frames a month may take: the game's pace
MCLK    ds 1                    ; frames since this month began, to 255
