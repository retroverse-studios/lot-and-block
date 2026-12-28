; Lot & Block, the grow test: the look test's block of lots, with a town
; that grows by itself. Lots marked for houses, shops and works are built
; on, a size at a time, when the town wants them. Everything costs money,
; tax comes in at the year's end, and a town that cannot pay goes bankrupt.
; ../kit/KIT.md explains the kit.

        processor 6502

SLICES          = 16            ; 32K. Each slice is 2K; the last is the kit's fixed slice
SL_MENU         = 0             ; room 0, where the kit starts: here, the title screen
SL_BLOCK        = 1             ; the room that shows a block
SL_SIM          = 2             ; the rules that work the town out, and the text: both called from the block's room
SL_CARD         = 3             ; the report card, called from the block's room too
SL_SEED         = 4             ; the room that lays out the world
SL_SIM2         = 6             ; the rules' sums that come once a month or less
SL_TEXT         = 5             ; the two lines of text under the block, called from the block's room
SL_OFFICE       = 7             ; the stick, while the office, the card or the map is up: called from the block's room

SL_YEARS        = 8             ; the years as they end, and their charts: called from the block's room
SL_CODE         = 9             ; the page that sends the town to a phone: a room of its own
SL_PACK         = 10            ; and what its code says, which the room goes to by itself
SL_CITY         = 11            ; and the town itself, packed for codes of its own: the same way
SL_KEEP         = 12            ; what is kept as the years go by, and the final grade's screens: called from the block's room
        IF SL_YEARS != SL_OFFICE + 1
            ECHO "block.inc takes the slice of the charts to be the one after the office's"
            ERR
        ENDIF

KIT_NO_MULTIPLY     = 1         ; parts of the kit this cartridge does not use
KIT_NO_CELLS        = 1
KIT_NO_HELP         = 1
KIT_KEEP_SELECT     = 1         ; SELECT is the next tool
KIT_TEXT_COLOUR     = 1         ; each of the two lines of text has a colour of its own: TEXT_COLOUR
KIT_DISPLAY_SWITCH  = 1         ; the title screen chooses scanlines or flicker

        include "kit_defs.inc"

ROOM_TITLE      = 0
ROOM_SEED       = 1
ROOM_BLOCK      = 2
ROOM_CODE       = 3             ; the charts' last page. The block's variables stay in place under it
LEVEL_EASY      = 0             ; the levels, as tools/town.py orders them
LEVEL_NORMAL    = 1
RAM_WORLD       = 1             ; the first RAM bank of the world, a byte a lot: a row of blocks to a bank

K_TREES         = 1
K_WATER         = 2             ; kinds of lot, as tools/town.py numbers them
K_ROAD          = 3
K_HOUSE         = 4
K_WORKS         = 6
K_POWER         = 7
K_PARK          = 8
K_FIRE          = 9             ; a fire house
K_LEVEE         = 10
K_SCHOOL        = 11
K_HEALTH        = 12
ROAD_BASE       = 16            ; the first of the sixteen road tiles
WORLD_W         = 96            ; the world: 8 blocks by 8, each 12 lots by 8
WORLD_H         = 64
NBX             = 8
NBY             = 8
BANK_UNITS      = 24            ; a bank's lots, 32 at a time

; The town's kept numbers, in the world's first RAM bank after its lots: the
; last year's end, for the report card. StatRd and StatWr reach them. A bank
; is 1K and the lots take 768 bytes of it, so there are 256 kept numbers.
STATS           = $F300
S_YPOP          = 0             ; people, shops and works at the last year's end, 16 bits each
S_YSHOPS        = 2
S_YWORKS        = 4
S_TAX           = 6             ; the last year's tax
S_KEEP          = 8             ; and upkeep
S_GRADE         = 10            ; and grade: 0 is A, down to 4, F. NO_GRADE: no year has ended
NSTATS          = 11
S_LEVEL         = 11            ; what the title screen chose: these three outlast a game
S_PICT          = 12            ; the picture: 0 scanlines, 1 solid
S_MAGIC         = 13            ; KEPT and KEPT2 once the two above have been set
S_WON           = 15            ; the year the town met its goal, or 0
S_NEWS          = 16            ; 0: the news is the year's. 1 to 64 a fire's: its block, by x 8 + bx, + 1. Then a flood's
S_PEND          = 17            ; 4 bytes, a service each: the change of rank that waits, an index of SvcFrom
S_CNT           = 21            ; 12 bytes: this month's count of each service at each rank
S_SUBJ          = 33            ; 4 bytes: the grade of each service's subject, as S_GRADE
S_COVER         = 37            ; 32 bytes, 8 a service, one a row of blocks: bit bx is set if the block is served
S_NEXT          = 69            ; and 32 for the services the rules have passed this month
S_SRV           = 101           ; 8 bytes: the people in blocks each service serves, counted in month SUBJ_MON
S_FINAL         = 109           ; the final grade + 1, once given: 0 before
S_END           = 110
S_FOCUS         = 110           ; the focus chosen on the title screen: kept with the level
S_LAND          = 111           ; and the land,
S_RSEED         = 112           ; and 2 bytes: the number a RANDOM land is drawn from
S_VAL           = 114           ; 2 bytes: this pass's count of the sizes of houses with a view
S_ROB           = 116           ; the sizes of shops robbed this year
S_LUCK          = 117           ; this year's windfall: 0 none, 1 a boom year, 2 a town fair, 3 a state grant
S_CAR           = 118           ; 8 bytes: the four cars, two each (cars.inc)
S_CRND          = 126           ; the cars' chance
S_CARN          = 127           ; and whose turn it was
S_SHOW          = 128           ; what the survey map shows: 0 plain, 1 to 4 the blocks a service serves
S_LNUM          = 129           ; the land's number, 0 to 255: what a RANDOM land was drawn from, or the one chosen. Kept with the level
S_LPICK         = 130           ; the land as the title showed it: 0 to NLANDS-1, or NLANDS, a land chosen by its number
S_SNAPN         = 131           ; pictures of the town taken so far: 0 to 2
S_SNAPX         = 132           ; where the picture being taken has reached: the column strip, and the row
S_SNAPY         = 133
S_SLIDE         = 134           ; the final grade's screen: 0 the grade, 1 to 3 the town in the years S_SY1 on
RAM_SNAP        = 9             ; three RAM banks, a picture of the town each: 768 bytes, a bit a lot
B_SNAP_TICKS    = 14            ; timer ticks a byte of a picture needs
FIN_FIRST       = $C0           ; CARD, the final grade's screen: the last picture is taken,
FIN_CLEAR       = $C1           ; the block is darkened,
FIN_TEXT        = $C2           ; the lines are drawn,
FIN_DYN         = $C3           ; then the grade and the focus,
FIN_DOTS        = $C4           ; or the town's dots,
FIN_SHOWN       = $C5           ; and it is up
S_HOLD          = 135           ; frames RESET has been held in the town: at RESET_HOLD, the title screen
S_SURE          = 136           ; the office's NEW TOWN line: 1 is YES
S_HISTN         = 137           ; the years kept, 0 to H_YEARS (keep.inc)
S_FIRES         = 138           ; the fires so far this year
S_THIS          = 139           ; this year's flood, and its windfall x 4
S_PTOP          = 140           ; which top the people's plot has, and the money's: of ChPer's
S_MTOP          = 141
S_CHART         = 142           ; the chart shown
S_CHFIN         = 143           ; 1: the charts follow the final grade, and turn by themselves
CH_FIRST        = $D0           ; CARD, the charts: the picture is darkened,
CH_TEXT         = $D1           ; the text is drawn,
CH_TOP          = $D2           ; what the plot counts to,
CH_LINES        = $D3           ; the lines
CH_BARS         = $D4           ; and the bars,
CH_SHOWN        = $D5           ; and it is up
CH_OPEN         = $D6           ; the report card asks for the last page, and with 1 more the first
S_CHANCE        = 144           ; a number picked by chance on the title screen, so that a phone knows a town again
RESET_HOLD      = 120
NO_FRAMES       = 90            ; frames the reason for a press that did nothing shows: too few for the news' tunes
S_CPAGE         = 145           ; the code shown: 0 the report, then the town's own
S_CPARTS        = 146           ; how many those are. 0: the town is not packed yet. $80: too many
S_CLAST         = 147           ; the bytes in the last
S_CCHECK        = 148           ; and the check on the lots
S_PCOL          = 149           ; the picture's colour, by the town's rank (years.inc, Colours)
END_FIRST       = $E0           ; CARD, the end of a bankrupt town (years.inc): the picture is darkened,
END_TEXT        = $E1           ; the lines are drawn,
END_SHOWN       = $E2           ; and it is up
END_HOLD        = 60            ; frames before fire starts a new town, so that one pressed already does not
; How long the game is. S_TERM is the title screen's choice, and the seed's
; room works the others out from it (SeedTerm, TermTab).
S_TERM          = 150           ; 0 to 3: 10, 25, 50 or 99 years. Kept with the level
S_GOALL         = 151           ; the goal: so many people, low byte and high,
S_GOALH         = 152
S_STEP          = 153           ; the years to a bar of the charts: 1, 1, 2 or 4
S_NEXTY         = 154           ; the next year to be kept for them. 0: no more
S_SNAP          = 155           ; the year the next picture of the town is due. 0: no more
S_SY1           = 156           ; the years the pictures are of: the first, the second,
S_SY2           = 157
S_GOALY         = 158           ; and the last, which is the goal's year
S_NOTED         = 159           ; the last year end YearKeep has seen to
        IF S_NOTED > 255
            ECHO "the kept numbers have 256 bytes"
            ERR
        ENDIF
B_SPEED         = 120           ; a month is two seconds at the normal pace, or as long as a pass over the world takes.
                                ; Slow is twice that and fast half: the office changes SPEED
NEWS_FRAMES     = 152           ; frames a fire's or a flood's news shows. The year's shows 200. The tunes count on both
CRIME_R         = $A3           ; a shop is robbed when chance gives this: one visit in 255
KEPT            = $A5
KEPT2           = $3C
NO_GRADE        = 5
        IF STATS < $F000 + WORLD_W * 8
            ECHO "the kept numbers lie over the world"
            ERR
        ENDIF

GREEN           = CELL_COL      ; the picture's colour with the TV type switch at black and white: the kit's green
TEXT_COL        = $9C           ; what the stick and fire will do: light blue,
TEXT_GREEN      = $CE           ; and with the switch at black and white a paler green
INFO_COL        = $0E           ; what there is to know: white
; The picture's colour is the town's, by its rank (RankCol, written by
; tools/town.py). years.inc works the three out every 8 frames (Colours).
TEXTCOL         = $F2F4         ; the colour of the first line of text, and 8 bytes on the second's: in the
                                ; picture's RAM bank, in bytes that are not shown
        IF TEXTCOL < COL8 + 80 || TEXTCOL + 8 > $F2FF
            ECHO "the text's colours lie over the picture"
            ERR
        ENDIF

; TEXT_COLOUR: X = the colour of a line of text. The kit uses it over each:
; A is 8 for the first and 16 for the second.
        MAC TEXT_COLOUR
        tax
        lda TEXTCOL-8,x
        tax
        ENDM

; ACTION_COLOUR: X = the colour of what the stick and fire will do.
        MAC ACTION_COLOUR
        ldx #TEXT_COL
        lda SWCHB
        and #$08
        bne .set
        ldx #TEXT_GREEN
.set
        ENDM

; Variables. The first few are used by the routines in the fixed slice, so
; both rooms have them in the same place.
        org ROOMZP
lp      ds 2                    ; a lot in the world's RAM, where it is read
lb      ds 1                    ; and its RAM bank
tbuf    ds 8                    ; a tile on its way to the picture, top row first
SHAREDZP_END
        org SHAREDZP_END
        include "rooms/title_zp.inc"
        org SHAREDZP_END
        include "rooms/seed_zp.inc"
SEEDZP_END
        org SHAREDZP_END
        include "rooms/block_zp.inc"
BLOCKZP_END
        include "send.inc"
        include "rooms/send_zp.inc"
        IF SEEDZP_END > WX
            ECHO "Seed's variables reach WX and WY, which it uses to find a lot"
            ERR
        ENDIF
        IF SEEDZP_END > $F4 || BLOCKZP_END > $F4
            ECHO "a room's variables leave under 12 bytes for the stack"
            ERR
        ENDIF
ZPEND   = BLOCKZP_END

        seg code

        org SL_MENU * $800
        rorg $F000
        include "titlepic.inc"          ; first: its tables may not cross a page
        include "rooms/title.inc"
        include "title.inc"
        ECHO "slice 0, the title:", [$F800 - *]d, "bytes free"

        org SL_BLOCK * $800
        rorg $F000
        include "rooms/block.inc"
        include "tiles.inc"
        include "tools.inc"
        ECHO "slice 1, the block:", [$F800 - *]d, "bytes free"

        org SL_SIM * $800
        rorg $F000
        include "rooms/sim.inc"
        ECHO "slice 2, the rules:", [$F800 - *]d, "bytes free"

        org SL_CARD * $800
        rorg $F000
        include "rooms/card.inc"
        ECHO "slice 3, the card:", [$F800 - *]d, "bytes free"

        org SL_SEED * $800
        rorg $F000
        include "rooms/seed.inc"
        include "world.inc"
        ECHO "slice 4, the world:", [$F800 - *]d, "bytes free"

        org SL_TEXT * $800
        rorg $F000
        include "rooms/text.inc"
        include "names.inc"
        ECHO "slice 5, the text:", [$F800 - *]d, "bytes free"

        org SL_SIM2 * $800
        rorg $F000
        include "rooms/cars.inc"        ; first: FarCall comes in at the slice's start
        ALIGN 256               ; the sums are timed to the cycle where they are: a branch
        include "rooms/sim2.inc"        ; that crosses a page is a cycle longer
        ECHO "slice 6, the sums:", [$F800 - *]d, "bytes free"

; MAPMARK: turn over the 12 by 8 dots of the block in column {1}, row BY, on
; the survey map. Two blocks are three column strips: an even block has a
; strip and the left half of the next, an odd one the right half of a strip
; and the next. It is written out where it is used, in the card's slice and
; the office's, and not called, so that the stack goes no deeper than it
; did when this was in the block's slice: 12 bytes are left for it.
        MAC MAPMARK
        lda {1}
        lsr
        sta WX
        asl
        adc WX                  ; carry is clear: 3 x half the block
        sta WX
        lda {1}
        lsr
        bcs .odd
        ldx WX
        lda #$FF
        jsr MapXor
        ldx WX
        inx
        lda #$F0
        bne .last
.odd    ldx WX
        inx
        lda #$0F
        jsr MapXor
        ldx WX
        inx
        inx
        lda #$FF
.last   jsr MapXor
        ENDM

        org SL_OFFICE * $800
        rorg $F000
        include "rooms/office.inc"
        ECHO "slice 7, the office:", [$F800 - *]d, "bytes free"

        org SL_YEARS * $800
        rorg $F000
        include "rooms/years.inc"
        ECHO "slice 8, the years:", [$F800 - *]d, "bytes free"

        org SL_CODE * $800
        rorg $F000
        include "rooms/code.inc"

        org SL_PACK * $800
        rorg $F000
        include "rooms/pack.inc"

        org SL_CITY * $800
        rorg $F000
        include "rooms/city.inc"

        org SL_KEEP * $800
        rorg $F000
        include "rooms/keep.inc"
        ECHO "slice 12, what is kept:", [$F800 - *]d, "bytes free"

        org 13 * $800
        rorg $F000
        ds (SLICES - 14) * $800, $FF

        SUBROUTINE              ; the kit's first local labels get a scope of their own
        include "kit_fixed.inc"

; The kit reads PlaceP0 and PlaceP1 with an index while it places the
; picture, and counts on 4 cycles each. Across a page it is 5, and every
; other frame of the solid picture sits 3 dots to the right. What this
; cartridge adds to the fixed slice moves the tables, so check them.
        IF (PlaceP0 / 256) != ((PlaceP0+1) / 256) || (PlaceP1 / 256) != ((PlaceP1+1) / 256)
            ECHO "PlaceP0 or PlaceP1 crosses a page: add or take a byte in cart_fixed.inc"
            ERR
        ENDIF
