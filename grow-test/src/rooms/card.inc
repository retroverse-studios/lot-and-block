; The report card: ten lines of text over the whole picture.
;
;   REPORT CARD  >   YEAR 03        right and left: the charts of the years (years.inc)
;   VILLAGE     CITY BY YR25        the rank by people (camp, village from 10, town from 40, city from
;                                   120), and the goal: CITY IN YR12 once it is one, MISSED after year 25
;   PEOPLE        0012    UP        each count now, and against the last year's end
;   SHOPS         0004  SAME
;   WORKS         0004  DOWN
;   LAST YEAR TAX      +0120        the last year's books
;   LAST YEAR UPKEEP   -0025
;   SAF A HLT B LRN C FUN B         a grade for each service: safety, health, learning, leisure, by the share of the people it serves:
;                                   fire houses, schools, parks. Counted once a year, in month 11
;   FUNDS              $1405
;   MONEY B      NEEDS POWER        the last year's grade, and what is wrong now
;
; The block's room calls CardStep through the fixed slice, a piece a unit:
; CARD is the piece's number and 1. The first 12 darken the block's picture,
; a column strip each. The next 20 are the half lines of the card as written
; below. The rest draw the town's numbers over them.
CARD_WIPE       = 12
CARD_STATIC     = 20
CARD_PIECES     = CARD_WIPE + CARD_STATIC + 19

        SUBROUTINE
CardStep
        lda CARD
        bpl .notmap
        jmp MapStep
.notmap ldx CARD                ; (the town office draws itself, in its own slice)
        inc CARD
        dex
        cpx #CARD_WIPE
        bcs .text
        jmp ColClear
.text   txa
        sbc #CARD_WIPE          ; carry is set
        tax
        cpx #CARD_STATIC
        bcs .number
        txa                     ; a half line: 12 characters, the even ones on the left
        lsr
        asl
        asl
        asl
        sta trow
        txa
        and #1
        beq .left
        lda #12
.left   sta tcol
        txa
        asl
        asl
        sta WX                  ; the piece x 12: 228 at most
        asl
        clc
        adc WX
        clc
        adc #<CardLines
        sta tptr
        lda #>CardLines
        adc #0
        sta tptr+1
        lda #12
        sta tlen
        jmp DrawStr
.number txa
        sbc #CARD_STATIC        ; carry is set
        tax
        lda CardRow,x
        sta trow
        lda CardCol,x
        sta tcol
        lda CardHi,x
        pha
        lda CardLo,x
        pha
        rts

; The pieces that are numbers, in order: the row and column of each, and
; its routine.
CardRow .byte 0, 8, 16, 16, 24, 24, 32, 32, 40, 48, 56, 56, 56, 56, 64, 72, 72, 8, 8
CardCol .byte 22, 0, 14, 20, 14, 20, 14, 20, 20, 20, 4, 10, 16, 22, 20, 6, 12, 12, 22
CardLo  .byte <(CardYear-1), <(CardRank-1)
        .byte <(CardPop-1), <(CardPopW-1), <(CardShops-1), <(CardShopsW-1), <(CardWorks-1), <(CardWorksW-1)
        .byte <(CardTax-1), <(CardKeep-1), <(CardSafe-1), <(CardHealth-1), <(CardLearn-1), <(CardLeisure-1), <(CardFunds-1)
        .byte <(CardGrade-1), <(CardWarn-1), <(CardGoal-1), <(CardGoalYr-1)
CardHi  .byte >(CardYear-1), >(CardRank-1)
        .byte >(CardPop-1), >(CardPopW-1), >(CardShops-1), >(CardShopsW-1), >(CardWorks-1), >(CardWorksW-1)
        .byte >(CardTax-1), >(CardKeep-1), >(CardSafe-1), >(CardHealth-1), >(CardLearn-1), >(CardLeisure-1), >(CardFunds-1)
        .byte >(CardGrade-1), >(CardWarn-1), >(CardGoal-1), >(CardGoalYr-1)

        SUBROUTINE
CardYear
        lda YEAR
CardTwo ldx #"0"                ; A, 0 to 99, as two characters at tcol
.tens   cmp #10
        bcc .units
        sbc #10
        inx
        bne .tens
.units  ora #"0"
        sta DIG+1
        stx DIG
        lda #2
        jmp CardZp

; The town's rank, by its people.
        SUBROUTINE
CardRank
        ldx #24                 ; a city
        lda POP+1
        bne .draw
        lda POP
        cmp #RANK_CITY
        bcs .draw
        ldx #16
        cmp #RANK_TOWN
        bcs .draw
        ldx #8
        cmp #RANK_VILLAGE
        bcs .draw
        ldx #0
.draw   txa
        clc
        adc #<CardRanks
        sta tptr
        lda #>CardRanks
        adc #0
        sta tptr+1
        lda #8
        sta tlen
        jmp DrawStr

; The goal: a city by year 25, or 80 people by year 10 and so on. The words,
; then the year: the one the town met it in, or the goal's.
        SUBROUTINE
CardGoal
        ldx #S_WON
        jsr StatRd
        tay
        ldx #6                  ; IN YR
        tya
        bne .what
        ldx #S_GOALY
        jsr StatRd
        cmp YEAR
        beq .missed
        ldx #0                  ; BY YR
        bcs .what
.missed ldx #12                 ; MISSED  YR
        lda #10
        bne .draw
.what   stx WX                  ; the people first, or CITY for the 200 of 25 years
        ldx #S_TERM
        jsr StatRd
        asl
        asl
        adc #<CardGoalN
        sta tptr
        lda #>CardGoalN
        adc #0
        sta tptr+1
        lda #4
        sta tlen
        jsr DrawStr
        ldx WX
        lda #6
.draw   sta tlen
        txa
        clc
        adc #<CardGoals
        sta tptr
        lda #>CardGoals
        adc #0
        sta tptr+1
        jmp DrawStr
CardGoalYr
        ldx #S_WON
        jsr StatRd
        cmp #0
        bne .year
        ldx #S_GOALY
        jsr StatRd
.year   jmp CardTwo

; A count, and whether it is up or down on the last year's end.
        SUBROUTINE
CardPop ldx #0
        beq CardCount
CardShops
        ldx #2
        bne CardCount
CardWorks
        ldx #4
CardCount
        lda POP,x
        ldy POP+1,x
        jmp CardNum
CardPopW
        ldx #0
        beq CardWord
CardShopsW
        ldx #2
        bne CardWord
CardWorksW
        ldx #4
CardWord
        jsr StatRd              ; the count a year ago: low,
        sta WY
        inx
        jsr StatRd              ; and high
        dex
        cmp POP+1,x
        bne .differ
        lda WY
        cmp POP,x
        beq .same
.differ bcs .down               ; it was more then
        lda #0
        beq .draw
.down   lda #4
        bne .draw
.same   lda #8
.draw   clc
        adc #<CardWords
        sta tptr
        lda #>CardWords
        adc #0
        sta tptr+1
        lda #4
        sta tlen
        jmp DrawStr

; The last year's books.
        SUBROUTINE
CardTax ldx #S_TAX
        bne .kept
CardKeep
        ldx #S_KEEP
.kept   jsr StatRd
        sta WX
        inx
        jsr StatRd
        tay
        lda WX
        jmp CardNum
CardFunds
        lda FUNDS
        ldy FUNDS+1
        jmp CardNum

; The last year's grade, the subjects', and the worst of what is wrong now.
        SUBROUTINE
CardSafe
        ldx #S_SUBJ+1           ; safety's
        bne .grade
CardHealth
        ldx #S_SUBJ+3
        bne .grade
CardLearn
        ldx #S_SUBJ+2           ; the schools'
        bne .grade
CardLeisure
        ldx #S_SUBJ             ; the parks'
        bne .grade
CardGrade
        ldx #S_GRADE
.grade  jsr StatRd
        tax
        lda CardGrades,x
        sta DIG                 ; the letter, and a space after it
        lda #" "
        sta DIG+1
.draw2  lda #2
        jmp CardZp
CardWarn
        ldx #36
        lda DEBT
        cmp #2
        bcs .draw               ; bankrupt
        ldx #24
        cmp #1
        bcs .draw               ; in debt
        ldx #12
        lda POWOK
        beq .draw               ; short of power
        ldx #0
.draw   txa
        clc
        adc #<CardWarns
        sta tptr
        lda #>CardWarns
        adc #0
        sta tptr+1
        lda #12
        sta tlen
        jmp DrawStr

; CardNum: the number in A (low) and Y (high), 0 to 9999, as four characters
; at tcol.
        SUBROUTINE
CardNum sta WX
        sty WY
        ldx #0
.place  ldy #"0"
.sub    sec
        lda WX
        sbc CardTenLo,x
        pha
        lda WY
        sbc CardTenHi,x
        bcc .done
        sta WY
        pla
        sta WX
        iny
        bne .sub
.done   pla
        sty DIG,x
        inx
        cpx #3
        bne .place
        lda WX
        ora #"0"
        sta DIG+3
        lda #4
; CardZp: draw A characters from DIG at tcol.
CardZp  sta tlen
        lda #DIG
        sta tptr
        lda #0
        sta tptr+1
        jmp DrawStr

CardTenLo   .byte <1000, <100, <10
CardTenHi   .byte >1000, >100, >10
CardGrades  .byte "ABCDF-"
CardWords   .byte "  UP", "DOWN", "SAME"
CardRanks   .byte "CAMP    ", "VILLAGE ", "TOWN    ", "CITY    "
CardGoalN   .byte "  80", "CITY", " 500", "1000"        ; as TERMS in tools/town.py has them: the test looks
CardGoals   .byte " BY YR", " IN YR", "MISSED  YR"
CardWarns   .byte "            ", " NEEDS POWER", "     IN DEBT", "    BANKRUPT"
CardLines
        .byte "REPORT CARD ", " >   YEAR 00"
        .byte "            ", "            "
        .byte "PEOPLE      ", "  0000      "
        .byte "SHOPS       ", "  0000      "
        .byte "WORKS       ", "  0000      "
        .byte "LAST YEAR TA", "X      +0000"
        .byte "LAST YEAR UP", "KEEP   -0000"
        .byte "SAF   HLT   ", "LRN   FUN   "
        .byte "FUNDS       ", "       $0000"
        .byte "MONEY -     ", "            "

; The survey map: the whole world on one screen, a dot a lot, 96 by 64. Roads
; and everything built are lit, water is every other dot, land is dark. The
; block the player is in is marked, and the mark blinks. Under it:
;
;   SURVEY MAP      BLOCK E4        columns A to H, rows 1 to 8
;   STICK: BLOCK    FIRE: GO
;
; CARD from MAP_FIRST says what to draw next: the four half lines, then the
; dots, MAP_BYTES bytes of 8 a step, then (MAP_REACH) the blocks the chosen
; service serves, turned over a block a step, then the block's name. At MAP_SHOWN the
; block's room moves the mark (block.inc, CardInput).
MAP_FIRST       = $80
MAP_DOTS        = $84
MAP_REACH       = $85
MAP_NAME        = $86
MAP_SHOWN       = $87
MAP_BYTES       = 4

        SUBROUTINE
MapStep and #$7F
        cmp #MAP_DOTS-MAP_FIRST
        bcs .dots
        tax
        inc CARD
        lda MapRow,x
        sta trow
        lda MapCol,x
        sta tcol
        clc
        lda #<MapLines
        adc MapCol,x            ; the second and fourth halves are 12 on,
        sta tptr
        lda #>MapLines
        adc #0
        sta tptr+1
        cpx #0
        bne .second
        stx WY                  ; the first half is the map's name, or whose reach it shows
        ldx #S_SHOW
        jsr StatRd
        tax
        beq .draw
        asl
        asl
        sta WX                  ; x 12
        asl
        clc
        adc WX
        adc #<(MapReach-12)     ; carry is clear
        sta tptr
        lda #>(MapReach-12)
        adc #0
        sta tptr+1
        bne .draw               ; always
.second cpx #2
        bcc .draw
        clc                     ; and the second line 24
        lda tptr
        adc #24
        sta tptr
        bcc .draw
        inc tptr+1
.draw   lda #12
        sta tlen
        jmp DrawStr
.dots   bne .name
        lda #MAP_BYTES
        sta SLOT
.byte   lda DY
        sta WY
        and #7
        tay
        ldx DX
        clc
        lda CardRowLo,y
        adc CardMul8,x
        sta lp
        lda CardRowHi,y
        adc #0
        sta lp+1
        lda DY                  ; the row of blocks is the RAM bank
        lsr
        lsr
        lsr
        clc
        adc #RAM_WORLD
        sta lb
        lda ColWLo,x
        sta wp
        lda ColWHi,x
        sta wp+1
        jsr MapByte
        inc DX
        lda DX
        cmp #12
        bcc .more
        lda #0
        sta DX
        inc DY
        lda DY
        cmp #WORLD_H
        bcc .more
        lda #0                  ; then the blocks a service serves, from the first
        sta DY
        inc CARD
        rts
.more   dec SLOT
        bne .byte
        rts
.name   cmp #MAP_NAME-MAP_FIRST
        beq .named
        ldx #S_SHOW             ; a block a unit: turn over the dots of each one served
        jsr StatRd
        tax                     ; (StatRd comes back with the flags of something else)
        beq .shown              ; the plain map has none
        asl
        asl
        asl
        clc
        adc #S_COVER-8
        adc DY                  ; carry is clear
        tax
        jsr StatRd
        ldx DX
        and CardBit,x
        beq .next
        lda BY                  ; MapXor works on row BY. No pushing: the stack is full
        sta WY
        lda DY
        sta BY
        MAPMARK DX
        lda WY
        sta BY
.next   inc DX
        lda DX
        cmp #NBX
        bcc .rret
        lda #0
        sta DX
        inc DY
        lda DY
        cmp #NBY
        bcc .rret
.shown  lda #$1F                ; the mark comes on with the next frame
        sta BLINK
        inc CARD
.rret   rts
.named  clc
        lda BX
        adc #"A"
        sta DIG
        clc
        lda BY
        adc #"1"
        sta DIG+1
        lda #ST_ROW
        sta trow
        lda #22
        sta tcol
        lda #MAP_SHOWN
        sta CARD
        lda #2
        jmp CardZp

CardBit .byte 1, 2, 4, 8, 16, 32, 64, 128
MapReach
        .byte "PARK REACH  ", "SAFETY REACH", "SCHOOL REACH", "HEALTH REACH"
MapRow  .byte ST_ROW, ST_ROW, KN_ROW, KN_ROW
MapCol  .byte 0, 12, 0, 12
MapLines
        .byte "SURVEY MAP  ", "    BLOCK   "
        .byte "STICK: BLOCK", "    FIRE: GO"
CardMul8 .byte 0, 8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88
CardRowLo
N       SET 0
        REPEAT 8
        .byte <($F000 + N * WORLD_W)
N       SET N + 1
        REPEND
CardRowHi
N       SET 0
        REPEAT 8
        .byte >($F000 + N * WORLD_W)
N       SET N + 1
        REPEND

