; Lot & Block, the colour look test: one block of the town, 10 lots by 8,
; the full width of the screen, each lot a picture of playfield blocks in
; colour. The lab kit gives the frame and the controls; the whole picture
; is drawn by a routine of this cartridge's (cart_fixed.inc).
; It is here to be looked at, beside the one-colour game.

        processor 6502

SLICES          = 16            ; 32K. Each slice is 2K; the last is the kit's fixed slice
SL_MENU         = 0             ; room 0, where the kit starts: the board

KIT_NO_MULTIPLY     = 1         ; parts of the kit this cartridge does not use
KIT_NO_CELLS        = 1
KIT_NO_HELP         = 1
KIT_NO_DOTS         = 1
KIT_SCANLINES       = 1
KIT_KEEP_SELECT     = 1         ; SELECT is the next tool

        include "kit_defs.inc"

ROOM_BOARD      = 0
RAM_DL          = 1             ; the RAM bank the board's lines are read from
DL              = $F000         ; 12 strips of 56 bytes, four to a page
DLW             = $F400         ; the same, to write
BRD             = $F300         ; and the board, a byte a lot
BRDW            = $F700
NLOTS           = 80

K_ROAD          = 3             ; the kinds of lot, as the grow test has them
K_HOUSE         = 4
K_WORKS         = 6

COL_CURSOR      = $04           ; the lot under the cursor is lit behind its picture
COL_HUD         = $0C

; Variables. The first few are used by routines in the fixed slice.
        org ROOMZP
pbuf    ds 14                   ; a lot on its way to the lines: 7 rows for each turn of lines
preg    ds 1                    ; which of the six playfield bytes it is in
prow    ds 1                    ; its row of lots, times 7
pkeep   ds 1                    ; the bits of that byte that are another lot's
pcnt    ds 1
pfam    ds 1
rp      ds 2
curprev ds 1                    ; the cursor's row of lots, times 7, less 7. $80: not shown
hudy    ds 1                    ; the chosen tool, times 8
        include "rooms/board_zp.inc"
BOARDZP_END
        IF BOARDZP_END > $F4
            ECHO "the room's variables leave under 12 bytes for the stack"
            ERR
        ENDIF
ZPEND   = BOARDZP_END

        seg code

        org SL_MENU * $800
        rorg $F000
        include "rooms/board.inc"
        include "tiles.inc"
        include "sample.inc"
        include "hud.inc"
        ECHO "slice 0, the board:", [$F800 - *]d, "bytes free"

        org 1 * $800
        rorg $F000
        ds (SLICES - 2) * $800, $FF

        include "kit_fixed.inc"
