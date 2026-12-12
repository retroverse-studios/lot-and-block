; Block's variables.
Q_SIZE  = 8
TOOL    ds 1                    ; the tool chosen, 0 to NTOOLS-1
BX      ds 1                    ; the block shown, 0-2 each way
BY      ds 1
CX      ds 1                    ; the cursor's lot in it, 0-11 and 0-7
CY      ds 1
OX      ds 1                    ; where the cursor was
OY      ds 1
FLIP    ds 1                    ; not 0: this move went to another block
DX      ds 1                    ; drawing the whole block: the next lot. DY = 8: done
DY      ds 1
QN      ds 1                    ; lots waiting to be drawn again
QX      ds Q_SIZE
QY      ds Q_SIZE
TD      ds 1                    ; text to draw: bit 0 the tool, 1 the block, 2 the lot's name, 3 the hint
BLINK   ds 1                    ; the cursor's frame shows while bit 4 is 0
RPT     ds 1                    ; frames until a held stick moves again
FDOWN   ds 1                    ; fire is being held
FUSED   ds 1                    ; and has changed the tool, so letting go builds nothing
SND     ds 1                    ; frames of sound left
WX      ds 1                    ; a lot in the world
WY      ds 1
PX      ds 1                    ; the lot being drawn
PY      ds 1
MASK    ds 1
BNUM    ds 2                    ; the block's name as characters: A1 to C3
; The rules' variables: the block's room shows some of them.
SIMZP
SLOT    ds 1                    ; the lot being looked at
ZK      ds 1                    ; its kind: 0 house, 2 shop, 4 works
LVL     ds 1                    ; its size, 0-3
ACC     ds 1                    ; not 0: a road is beside it
DIRT    ds 1                    ; not 0: a built works is beside it
RND     ds 1                    ; chance
SWX     ds 1                    ; the next lot to look at, in the world
SWY     ds 1
MONTH   ds 1                    ; passes over the world so far
CNT     ds 6                    ; this pass's count of sizes: houses, shops, works, 16 bits each
CSTN    ds 1                    ; and of power stations
POP     ds 2                    ; the last pass's counts
SHOPS   ds 2
WORKS   ds 2
STN     ds 1
WANT    ds 3                    ; not 0: the town wants more houses, shops, works
POWOK   ds 1                    ; not 0: the power stations can serve the town
SIMZP_END
DIG     ds 4                    ; a number as characters
SPEED   ds 1                    ; lots the rules may look at in a frame: the game's pace
SIMN    ds 1                    ; and how many are left this frame
