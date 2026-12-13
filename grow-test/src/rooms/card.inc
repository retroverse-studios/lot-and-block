; The report card: ten lines of text over the whole picture.
;
;   REPORT CARD      YEAR 03
;   VILLAGE     CITY BY YR25        the rank by people (camp, village from 10, town from 40, city from
;                                   120), and the goal: CITY IN YR12 once it is one, MISSED after year 25
;   PEOPLE        0012    UP        each count now, and against the last year's end
;   SHOPS         0004  SAME
;   WORKS         0004  DOWN
;   LAST YEAR TAX      +0120        the last year's books
;   LAST YEAR UPKEEP   -0025
;   SAFE A LEARN C LEISURE B        a grade for each service, by the share of the people it serves:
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
CARD_PIECES     = CARD_WIPE + CARD_STATIC + 18

        SUBROUTINE
CardStep
        lda CARD
        bpl .notmap
        jmp MapStep
.notmap cmp #OFFICE_FIRST
        bcc .card
        jmp OfficeStep
.card   ldx CARD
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
CardRow .byte 0, 8, 16, 16, 24, 24, 32, 32, 40, 48, 56, 56, 56, 64, 72, 72, 8, 8
CardCol .byte 22, 0, 14, 20, 14, 20, 14, 20, 20, 20, 4, 12, 22, 20, 6, 12, 12, 22
CardLo  .byte <(CardYear-1), <(CardRank-1)
        .byte <(CardPop-1), <(CardPopW-1), <(CardShops-1), <(CardShopsW-1), <(CardWorks-1), <(CardWorksW-1)
        .byte <(CardTax-1), <(CardKeep-1), <(CardSafe-1), <(CardLearn-1), <(CardLeisure-1), <(CardFunds-1)
        .byte <(CardGrade-1), <(CardWarn-1), <(CardGoal-1), <(CardGoalYr-1)
CardHi  .byte >(CardYear-1), >(CardRank-1)
        .byte >(CardPop-1), >(CardPopW-1), >(CardShops-1), >(CardShopsW-1), >(CardWorks-1), >(CardWorksW-1)
        .byte >(CardTax-1), >(CardKeep-1), >(CardSafe-1), >(CardLearn-1), >(CardLeisure-1), >(CardFunds-1)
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

; The goal: a city by GOAL_YEAR. The words, then the year: the one it became
; a city in, or the goal's.
        SUBROUTINE
CardGoal
        ldx #S_WON
        jsr StatRd
        tay
        ldx #12                 ; CITY IN
        tya
        bne .draw
        ldx #0                  ; CITY BY
        lda YEAR
        cmp #GOAL_YEAR
        bcc .draw
        ldx #24                 ; MISSED
.draw   txa
        clc
        adc #<CardGoals
        sta tptr
        lda #>CardGoals
        adc #0
        sta tptr+1
        lda #10
        sta tlen
        jmp DrawStr
CardGoalYr
        ldx #S_WON
        jsr StatRd
        cmp #0
        bne .year
        lda #GOAL_YEAR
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
        ldx #S_SUBJ+1           ; the fire houses'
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
        ldx tcol                ; the money grade has its letter first, the subjects' a space first
        cpx #6
        beq .first
        sta DIG+1
        lda #" "
        sta DIG
        bne .draw2
.first  sta DIG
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
CardGoals   .byte "CITY BY YR  ", "CITY IN YR  ", "MISSED  YR  "
CardWarns   .byte "            ", " NEEDS POWER", "     IN DEBT", "    BANKRUPT"
CardLines
        .byte "REPORT CARD ", "     YEAR 00"
        .byte "            ", "            "
        .byte "PEOPLE      ", "  0000      "
        .byte "SHOPS       ", "  0000      "
        .byte "WORKS       ", "  0000      "
        .byte "LAST YEAR TA", "X      +0000"
        .byte "LAST YEAR UP", "KEEP   -0000"
        .byte "SAFE   LEARN", "   LEISURE  "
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
; dots, MAP_BYTES bytes of 8 a step, then the block's name. At MAP_SHOWN the
; block's room moves the mark (block.inc, CardInput).
MAP_FIRST       = $80
MAP_DOTS        = $84
MAP_NAME        = $85
MAP_SHOWN       = $86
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
        cpx #2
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
        lda #$1F                ; the mark comes on with the next frame
        sta BLINK
        inc CARD
        rts
.more   dec SLOT
        bne .byte
        rts
.name   clc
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

; The town office: what the OFFICE tool opens, so that the strip of tools
; holds only things to build.
;
;         TOWN OFFICE
;     > TAX RATE      5%            left and right change it
;       REPORT CARD
;       SURVEY MAP
;       BACK TO TOWN
;
;   MONEY           BY YR 25        the focus chosen on the title screen, and when the final
;                                   grade comes; then FINAL and the grade
;
; CARD from OFFICE_FIRST: 12 pieces darken the block's picture, 10 are the
; half lines (office.inc, written by tools/town.py), 3 the focus's line, then from OFFICE_DYN
; the four marks and the rate. At OFFICE_SHOWN the block's room reads the
; stick (block.inc, CardInput), and sets CARD back to OFFICE_DYN to draw
; the marks and the rate again. DX is the line marked.
OFFICE_FIRST    = $40
OFFICE_DYN      = OFFICE_FIRST + 25
OFFICE_SHOWN    = OFFICE_FIRST + 30

        SUBROUTINE
OfficeStep
        inc CARD
        and #$3F
        tax
        cpx #12
        bcs .lines
        jmp ColClear
.lines  sbc #12                 ; carry is set
        tax
        cpx #10
        bcs .marks
        lsr
        tay
        lda OfficeRow,y
        sta trow
        txa
        and #1
        beq .left
        lda #12
.left   sta tcol
        txa
        asl
        asl
        sta WX                  ; the piece x 12
        asl
        clc
        adc WX
        clc
        adc #<OfficeLines
        sta tptr
        lda #>OfficeLines
        adc #0
        sta tptr+1
        lda #12
        sta tlen
        jmp DrawStr
.marks  sbc #10                 ; carry is set
        cmp #3
        bcs .marks2
        tay                     ; the focus's line: its name, then the year the final
        lda #56                 ; grade comes, or the grade
        sta trow
        lda #12
        sta tlen
        cpy #0
        bne .fright
        sty tcol
        ldx #S_FOCUS
        jsr StatRd
        asl
        asl
        sta WX                  ; x 12
        asl
        clc
        adc WX
        clc
        adc #<OfficeFocus
        sta tptr
        lda #>OfficeFocus
        adc #0
        sta tptr+1
        jmp DrawStr
.fright sty WY                  ; StatRd uses Y
        ldx #S_FINAL
        jsr StatRd
        tax
        ldy WY
        cpy #2
        beq .fgrade
        sta tcol                ; 12 is its column too
        lda #12
        sta tcol
        lda #<OfficeBy
        cpx #0
        beq .fby
        lda #<(OfficeBy+12)
.fby    sta tptr
        lda #>OfficeBy
        sta tptr+1
        jmp DrawStr
.fgrade cpx #0
        beq .fnone
        lda CardGrades-1,x
        sta DIG+1
        lda #" "
        sta DIG
        lda #22
        sta tcol
        lda #2
        jmp CardZp
.fnone  rts
.marks2 sbc #3                  ; carry is set
        cmp #4
        bcs .rate
        tax
        lda OfficeRow+1,x
        sta trow
        lda #2
        sta tcol
        lda #" "
        sta DIG+1
        cpx DX
        bne .blank
        lda #">"
.blank  sta DIG
        lda #2
        jmp CardZp
.rate   lda RATE
        ora #"0"
        sta DIG
        lda #"%"
        sta DIG+1
        lda OfficeRow+1
        sta trow
        lda #18
        sta tcol
        lda #2
        jmp CardZp

OfficeRow   .byte 8, 24, 32, 40, 48
        include "office.inc"
