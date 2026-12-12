; Lot & Block, the grow test: the look test's block of lots, with a town
; that grows by itself. Lots marked for houses, shops and works are built
; on, a size at a time, when the town wants them. Everything costs money,
; tax comes in at the year's end, and a town that cannot pay goes bankrupt.
; ../kit/KIT.md explains the kit.

        processor 6502

SLICES          = 16            ; 32K. Each slice is 2K; the last is the kit's fixed slice
SL_MENU         = 0             ; room 0, where the kit starts: here, the room that lays out the world
SL_BLOCK        = 1             ; the room that shows a block
SL_SIM          = 2             ; the rules that work the town out, and the text: both called from the block's room

KIT_NO_MULTIPLY     = 1         ; parts of the kit this cartridge does not use
KIT_NO_CELLS        = 1
KIT_NO_HELP         = 1
KIT_KEEP_SELECT     = 1         ; SELECT is the next tool
KIT_DISPLAY_SWITCH  = 1         ; the left difficulty switch chooses scanlines or flicker

        include "kit_defs.inc"

ROOM_SEED       = 0
ROOM_BLOCK      = 1
RAM_WORLD       = 1             ; the RAM bank that holds the world, a byte a lot

K_WATER         = 2             ; kinds of lot, as tools/town.py numbers them
K_ROAD          = 3
K_HOUSE         = 4
K_WORKS         = 6
K_POWER         = 7
K_PARK          = 8
ROAD_BASE       = 16            ; the first of the sixteen road tiles
WORLD_W         = 36            ; the test world: 3 blocks by 3
WORLD_H         = 24

LAMP            = $FE           ; the picture's colour, with the TV type switch at colour
GREEN           = CELL_COL      ; and with it at black and white: the kit's green

; Variables. The first few are used by the routines in the fixed slice, so
; both rooms have them in the same place.
        org ROOMZP
lp      ds 2                    ; a lot in the world's RAM, to read
lpw     ds 2                    ; and to write
tbuf    ds 8                    ; a tile on its way to the picture, top row first
SHAREDZP_END
        org SHAREDZP_END
        include "rooms/seed_zp.inc"
SEEDZP_END
        org SHAREDZP_END
        include "rooms/block_zp.inc"
BLOCKZP_END
        IF SEEDZP_END > $F4 || BLOCKZP_END > $F4
            ECHO "a room's variables leave under 12 bytes for the stack"
            ERR
        ENDIF
ZPEND   = BLOCKZP_END

        seg code

        org SL_MENU * $800
        rorg $F000
        include "rooms/seed.inc"
        include "world.inc"
        ECHO "slice 0, the world:", [$F800 - *]d, "bytes free"

        org SL_BLOCK * $800
        rorg $F000
        include "rooms/block.inc"
        include "tiles.inc"
        include "tools.inc"
        ECHO "slice 1, the block:", [$F800 - *]d, "bytes free"

        org SL_SIM * $800
        rorg $F000
        include "rooms/sim.inc"
        include "rooms/text.inc"
        include "names.inc"
        ECHO "slice 2, the rules:", [$F800 - *]d, "bytes free"

        org 3 * $800
        rorg $F000
        ds (SLICES - 4) * $800, $FF

        SUBROUTINE              ; the kit's first local labels get a scope of their own
        include "kit_fixed.inc"
