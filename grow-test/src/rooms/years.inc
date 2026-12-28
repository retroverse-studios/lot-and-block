; The years: what each one was like is kept as it ends, and three pages of
; charts show them, a column a year.
;
;   PEOPLE     CITY LINE 200        MONEY AT EACH YEAR END        GRADES   TALL: A  LOW: F
;   400                             $2000                         MONEY  a strip for each
;         a bar a year, and a             a bar a year            SAFE   subject: 8 rows
;         dotted line at a city                                   HLTH   for an A, 1 for
;        1  5  10  15  20 25              1  5  10  15  20 25     LEARN  an F
;   FIRES  a row a fire, to 5       LOSS   a year that lost       FUN
;   FLOOD  low, or high if big      LUCK   a grant, boom or fair       1  5  10  15  20 25
;   < MORE >      FIRE: BACK        < MORE >      FIRE: BACK      < MORE >      FIRE: BACK
;
; Left and right on the report card open them, and go round them and the
; card. They also follow the final grade's screens by themselves.
;
; The town's years are kept after the pictures of the town in two of the
; RAM banks (RAM_SNAP), 25 years to a kind of number: H_POP on, below.
; tools/town.py has the same in Town.hist and chart_dots.
;
; The block's room calls the slice's start with X = 0 for the stick, 1 for
; the next piece to draw, 2 when a year may have ended, and 3 for the colours.
;
; What a bankrupt town comes to is here too (EndStep).
H_YEARS         = GOAL_YEAR
H_POP           = 0             ; people, shops, works and funds, low byte and high
H_FUNDS         = 6
H_BANK2         = 8             ; from here on they are in the second bank:
H_GRADE         = 8             ; the year's grade,
H_SUBJ          = 9             ; the four subjects', as S_SUBJ has them: parks, safety, schools, health
H_FIRES         = 13            ; how many fires,
H_EVENTS        = 14            ; and bits: 0-1 the flood, 2-3 the windfall, 4 a loss, 5 in debt
CHPAGES         = 4             ; the last is the town as a code for a phone, a room of its own (code.inc)

; While a chart is up nothing waits to be drawn, so the queue's bytes are free.
CHM1    = QX                    ; the bar being drawn: its mask in its strip, and in the next,
CHM2    = QX+1
CHH     = QX+2                  ; its height, 0 when the next bar is still to be worked out,
CHB     = QX+3                  ; its base,
CHSTR   = QX+4                  ; and its strip
CHPG    = QX+5                  ; the page,
CHTP    = QY                    ; and which top its plot has, in the tables of tops
CHV     = WX                    ; a year's number, 2 bytes
        IF Q_SIZE < 6 || WY != WX+1
            ECHO "the charts keep six bytes in the queue, and use WX and WY as a pair"
            ERR
        ENDIF

        SUBROUTINE
YearsEntry
        txa
        beq ChInput
        dex
        bne .year
        jmp ChStep
.year   dex
        beq .keep
        jmp Colours
.keep   jmp YearKeep

; ---------------------------------------------------------------- the stick
; Carry comes back set when the block is to be drawn again.
        SUBROUTINE
ChInput sta AUDV1               ; no tune while the town waits
        lda CARD
        cmp #END_FIRST
        bcc .charts0
        jmp EndInput
.charts0
        cmp #CH_FIRST
        bcs .fire
        cmp #FIN_SHOWN          ; the final grade's screens: nothing until one is up
        bne .stay
.fire   lda btnNew
        bpl .nofire
        lda DEBT                ; fire: back to the town, or to a bankrupt one's end
        cmp #2
        bcs .end
        lda #0
        sta CARD
        sec
        rts
.end    lda #0
        sta DX
        lda #END_FIRST
        sta CARD
        clc
        rts
.nofire lda CARD
        cmp #FIN_SHOWN
        bne .charts
        inc BLINK               ; the final grade: after 256 frames the next of its screens
        bne .stay
        ldx #S_SLIDE
        jsr StatRd
        clc
        adc #1
        and #3
        jsr StatWr              ; (keeps A)
        cmp #0
        bne .final
        ldx #S_CHFIN            ; and after the last the charts, which then turn by themselves
        lda #1
        jsr StatWr
        lda #0
        jsr ChOpen
        clc
        rts
.charts lda joyNew
        and #$C0
        beq .auto
        asl                     ; carry: right
        ldx #S_CHART
        jsr StatRd              ; (keeps carry)
        bcs .right
        sbc #0                  ; 1 less: carry is clear
        jmp .go
.right  adc #0                  ; 1 more
.go     tay
        ldx #S_CHFIN            ; and they turn no more by themselves
        lda #0
        sty tbuf
        jsr StatWr
        lda tbuf
        cmp #CHPAGES            ; past either end is the report card
        bcs .card
        jsr ChOpen
.stay   clc
        rts
.card   lda #0
        sta DX
        sta DY
        lda #1
        sta CARD
        clc
        rts
.auto   lda CARD
        cmp #CH_SHOWN
        bne .stay
        ldx #S_CHFIN
        jsr StatRd
        lsr
        bcc .stay
        inc BLINK               ; after the final grade each stays for 256 frames
        bne .stay
        ldx #S_CHART
        jsr StatRd
        clc
        adc #1
        cmp #CHPAGES
        bcs .final
        jsr ChOpen
        clc
        rts
.final  lda #0                  ; and then the grade again
        sta DX
        lda #FIN_CLEAR
        sta CARD
        clc
        rts

; ChOpen: page A, from its first piece.
ChOpen  ldx #S_CHART
        jsr StatWr
        lda #0
        sta DX
        lda #CH_FIRST
        sta CARD
        jmp Colours             ; now, so that the code's page has them too

; ---------------------------------------------------------------- the pieces
; CARD: CH_FIRST darkens the block or the page before, a column strip a
; piece (DX). CH_TEXT draws the lines of text, a half a piece. CH_TOP is what
; the plot counts to. CH_LINES draws the lines, one a piece. CH_BARS draws
; the bars: DX is the year and DY which of the page's plots. A tall bar takes
; up to three pieces.
        SUBROUTINE
ChStep  lda CARD
        cmp #END_FIRST
        bcc .chart
        jmp EndStep
.chart  cmp #CH_TEXT
        bcc .wipe
        cmp #CH_OPEN
        bcc .text
        sbc #CH_OPEN            ; the report card asks: CH_OPEN for the last page, 1 more for
        eor #1                  ; the first
        beq .open
        lda #CHPAGES-1
.open   jsr ChOpen
        ldx #S_CHFIN
        lda #0
        jmp StatWr
.wipe
        ldx DX
        inc DX
        cpx #11
        bcc .dark
        jsr ChNext
        ldx #11
.dark   jmp ColClear
.text   cmp #CH_TEXT
        bne .top
        ldx #S_CHART
        jsr StatRd
        sta CHPG
        tax
        lda DX
        cmp ChHalves,x
        bcs ChNext
        lsr
        clc
        adc ChLine0,x
        tay
        lda ChRows,y
        sta trow
        lda DX
        and #1
        beq .left
        lda #12
.left   sta tcol
        tya
        asl
        sta WX
        lda DX
        and #1
        ora WX
        tay
        inc DX
        lda ChHalf,y
        asl
        asl
        sta WX
        asl
        ldx #>ChText
        adc WX                  ; x 12, which may be past 255
        bcc .near
        inx
        clc
.near   adc #<ChText
        sta tptr
        bcc .page
        inx
.page   stx tptr+1
        lda #12
        sta tlen
        jmp DrawStr
.top    cmp #CH_TOP
        bne .lines
        ldx CHPG
        cpx #2
        beq ChNext
        bcs .code
        jsr ChScale
        stx CHTP
        txa
        asl
        sta WX
        asl
        adc WX                  ; x 6
        adc #<ChTops
        sta tptr
        lda #>ChTops
        adc #0
        sta tptr+1
        lda #PLOT_BASE-PLOT_ROWS+1
        sta trow
        lda #0
        sta tcol
        lda #6
        sta tlen
        jsr DrawStr
; ChNext: on to the next kind of piece.
ChNext  lda #0
        sta DX
        sta DY
        sta CHH
        sta CHM1
        sta CHM2
        inc CARD
        rts
.code   lda #CH_SHOWN           ; the code: over to its room, from its first piece
        sta CARD
        lda #ROOM_CODE
        sta room
        ldx #S_CPAGE            ; the report first, and the town is not packed
        lda #0
        jsr StatWr
        inx
        jsr StatWr
        lda #0
        sta QST
        sta QI
        sta QK
        rts
.lines  cmp #CH_LINES
        bne .bars
        ldx CHPG                ; the page's lines: their rows, and dotted or not
        lda ChLinAt,x
        clc
        adc DX
        inc DX
        tax
        lda ChLinRow,x
        beq ChNext
        bpl .row
        ldx CHTP                ; the city's line is where the plot puts it
        lda ChGoal,x
        ldy #$55
        bne .draw
.row    ldy #$55                ; (dotted: every other dot)
        cmp #PLOT_BASE+1
        bne .draw
        ldy #$FF
.draw   sta CHB
        sty CHV
        lda #1
        sta CHH
        lda #11                 ; from the right, to where the first year is
        sta CHSTR
.strip  ldx CHSTR
        lda CHV
        cpx #2
        bne .whole
        and #$0F
.whole  jsr ChBar
        dec CHSTR
        lda CHSTR
        cmp #2
        bcs .strip
        rts

.bars   cmp #CH_BARS
        bne .ret
        lda CHH
        bne .more
        ldx #S_HISTN            ; a new bar: is there such a year?
        jsr StatRd
        sta CHV
        lda DX
        cmp CHV
        bcc .year
        lda #0                  ; no: the page is drawn
        sta BLINK
        lda #CH_SHOWN
        sta CARD
.ret    rts
.year   jsr ChHeight            ; how high it is
        sta CHH
        cmp #0
        beq .next               ; nothing to draw
        lda DX                  ; its dots: 20 + 3 x the year
        asl
        adc DX
        adc #CHART_X
        sta CHSTR
        and #7
        tax
        lda ChMask1,x
        sta CHM1
        lda ChMask2,x
        sta CHM2
        lsr CHSTR
        lsr CHSTR
        lsr CHSTR
        lda CHH
        cmp #11
        bcs .ret                ; a tall one is drawn next time
.more   lda CHM1
        beq .second
        ldx CHSTR
        jsr ChBar
        lda #0
        sta CHM1
        lda CHH
        cmp #11
        bcs .ret
.second lda CHM2
        beq .next
        ldx CHSTR
        inx
        jsr ChBar
        lda #0
        sta CHM2
.next   lda #0
        sta CHH
        inc DY                  ; the year's next plot, or the next year
        ldx CHPG
        lda DY
        cmp ChPlots,x
        bcc .ret
        lda #0
        sta DY
        inc DX
        rts

; ChBar: turn over the dots of mask A in column strip X, for CHH rows up from
; row CHB.
        SUBROUTINE
ChBar   sta tbuf
        lda ColWLo,x
        sta wp
        sta lp
        lda ColWHi,x
        sta wp+1
        sec
        sbc #>WOFF              ; the same bytes where they are read
        sta lp+1
        lda #78                 ; the kernel counts down: 79 - the top row
        sbc CHB                 ; carry is set
        clc
        adc CHH
        tay
        ldx CHH
        jmp MapRows

; ChScale: X = the top the page's plot has, in the tables of tops.
        SUBROUTINE
ChScale ldx #S_PTOP
        lda CHPG
        beq .people
        ldx #S_MTOP
        jsr StatRd
        clc
        adc #PTOPS
        tax
        rts
.people jsr StatRd
        tax
        rts

; ChHeight: A = how high the bar of year DX is in plot DY, and CHB its base.
        SUBROUTINE
ChHeight
        lda CHPG
        cmp #2
        bne .plot
        ldx DY                  ; the grades: 8 rows for an A, 1 for an F
        lda ChGrBase,x
        sta CHB
        lda ChGrOf,x
        jsr YearRd
        cmp #NO_GRADE
        bcs .none
        tax
        lda ChGrHigh,x
        rts
.none   lda #0
        rts
.plot   ldx DY
        bne .marks
        lda #PLOT_BASE
        sta CHB
        ldx CHPG                ; the people, or the money
        lda ChBig,x
        jsr YearRd
        sta CHV
        ldx CHPG
        ldy ChBig,x
        iny
        tya
        jsr YearRd
        sta CHV+1
        ora CHV
        beq .none
        ldx CHTP
        ldy #0
        clc                     ; one less, so that a dot stands for any part of it
        bcc .less
.dot    sec
.less   lda CHV
        sbc ChPer,x
        sta CHV
        lda CHV+1
        sbc #0
        sta CHV+1
        iny
        bcc .high
        cpy #PLOT_ROWS
        bne .dot
.high   tya
        rts
.marks  lda ChMkBase-1,x        ; the two rows of marks
        sta CHB
        lda CHPG
        bne .money
        dex
        bne .flood
        lda #H_FIRES            ; a row a fire
        jsr YearRd
        cmp #5
        bcc .few
        lda #5
.few    rts
.flood  jsr .events
        and #3
        tax
        lda ChFlood,x
        rts
.money  dex
        bne .luck
        jsr .events
        and #$10
        bpl .any
.luck   jsr .events
        and #$0C
.any    beq .few
        lda #5
        rts
.events lda #H_EVENTS           ; and into YearRd

; YearRd: A = number A of year DX.
; (Nothing here may call deeper: the stack has no room.)
YearRd  tax
        ldy #RAM_SNAP
        cpx #H_BANK2
        bcc .one
        iny
.one    sty lb
        clc
        lda ChAt,x
        adc DX
        sta lp
        lda #$F3
        sta lp+1
        jmp LotRd

; ---------------------------------------------------------------- a year ends
; YearKeep: the block's room asks before each year's first month. If the year
; that has ended is not kept yet, it is kept now. Carry set: the town goes no
; further, because it is bankrupt.
        SUBROUTINE
YearKeep
        lda YEAR
        beq .go
        cmp #H_YEARS+1
        bcs .go
        ldx #S_HISTN
        jsr StatRd
        cmp YEAR
        bcc .keep
.go     lda DEBT
        cmp #2
        rts
.keep   lda YEAR
        jsr StatWr
        lda #H_POP              ; people, shops and works, side by side in the zero page
        jsr .at
        lda #0
        sta tbuf
.six    ldx tbuf
        lda POP,x
        jsr .put
        inc tbuf
        lda tbuf
        cmp #6
        bne .six
        lda FUNDS
        jsr .put
        lda FUNDS+1
        jsr .put
        lda #H_GRADE            ; the second bank: the grade,
        jsr .at
        ldx #S_GRADE
        jsr StatRd
        jsr .put
        lda #S_SUBJ             ; the subjects,
        sta tbuf
.subj   ldx tbuf
        jsr StatRd
        jsr .put
        inc tbuf
        lda tbuf
        cmp #S_SUBJ+4
        bne .subj
        ldx #S_FIRES            ; the fires,
        jsr StatRd
        jsr .put
        ldx #S_THIS             ; and what came by chance, with a loss and a debt
        jsr StatRd
        ldx NETS
        beq .gain
        ora #$10
.gain   ldx DEBT
        beq .paid
        ora #$20
.paid   jsr .put
        ldx #S_FIRES
        lda #0
        jsr StatWr
        ldx #S_LUCK             ; the year ahead already has its flood and its luck
        jsr StatRd
        asl
        asl
        ora FLD
        ldx #S_THIS
        jsr StatWr
        ldx #S_PTOP             ; and does each plot still hold its highest year?
        jsr StatRd
        tay
.ptop   lda ChTopLo,y
        cmp POP
        lda ChTopHi,y
        sbc POP+1
        bcs .pset
        iny
        cpy #PTOPS-1
        bne .ptop
.pset   tya
        ldx #S_PTOP
        jsr StatWr
        ldx #S_MTOP
        jsr StatRd
        tay
.mtop   lda ChTopLo+PTOPS,y
        cmp FUNDS
        lda ChTopHi+PTOPS,y
        sbc FUNDS+1
        bcs .mset
        iny
        cpy #MTOPS-1
        bne .mtop
.mset   tya
        ldx #S_MTOP
        jsr StatWr
        jmp .go

.at     tax                     ; lp and lb where this year's number A goes
        ldy #RAM_SNAP
        cpx #H_BANK2
        bcc .bank
        iny
.bank   sty lb
        clc
        lda ChAt,x
        adc YEAR
        sec
        sbc #1
        sta lp
        lda #$F3
        sta lp+1
        rts
.put    jsr LotWr               ; A is this year's, and on to the next kind of number
        clc
        lda lp
        adc #H_YEARS
        sta lp
        rts

ChAt    .byte 0, H_YEARS, 2*H_YEARS, 3*H_YEARS, 4*H_YEARS, 5*H_YEARS, 6*H_YEARS, 7*H_YEARS
        .byte 0, H_YEARS, 2*H_YEARS, 3*H_YEARS, 4*H_YEARS, 5*H_YEARS, 6*H_YEARS
        IF 8*H_YEARS > 256
            ECHO "a RAM bank has 256 bytes for the years"
            ERR
        ENDIF
ChMask1 .byte $C0, $60, $30, $18, $0C, $06, $03, $01
ChMask2 .byte 0, 0, 0, 0, 0, 0, 0, $80
ChPlots .byte 3, 3, 5           ; how many plots a page has
ChBig   .byte H_POP, H_FUNDS
ChMkBase .byte 60, 68
ChFlood .byte 0, 2, 5, 5
ChGrOf  .byte H_GRADE, H_SUBJ+1, H_SUBJ+3, H_SUBJ+2, H_SUBJ
ChLinAt .byte 0, 1, 2           ; the lines of each page: $FF is the city's. 0 ends them
ChLinRow .byte $FF, PLOT_BASE+1, 0
; ---------------------------------------------------------------- the colours
; The picture is in the town's colour: its rank's, by its people, and red in
; debt or bankrupt. What the stick and fire will do is light blue and what
; there is to know is white. In the town, and in the office, that is the tool
; and then the lot or the news. The other pages have it the other way about,
; and the report card's two lines are both to be read.
        SUBROUTINE
Colours lda SWCHB               ; the TV type switch
        and #$08
        bne .colour
        lda #GREEN
        ldy #TEXT_GREEN
        bne .set
.colour ldx #4
        lda DEBT
        bne .got
        dex
        lda POP+1
        bne .got
        lda POP
.rank   cmp RankFrom-1,x
        bcs .got
        dex
        bne .rank
.got    lda RankCol,x
        ldy #TEXT_COL
.set    sty r1
        ldx #S_PCOL
        jsr StatWr
        ldx r1
        lda CARD
        beq .town
        bmi .page
        cmp #OFFICE_FIRST
        bcs .town
        ldx #INFO_COL           ; the report card
.page   lda #INFO_COL
        jmp TextCols
.town   txa
        ldx #INFO_COL
        jmp TextCols
RankFrom .byte RANK_1, RANK_2, RANK_3
RankCol .byte RANK_COL0, RANK_COL1, RANK_COL2, RANK_COL3, DEBT_COL

; ---------------------------------------------------------------- the end of a bankrupt town
; It used to stay on the screen, stopped, as if the game went on. Now the
; news shows for three seconds, and then this comes up and stays:
;
;           YEAR 16
;          BANKRUPT
;    TWO YEAR ENDS IN DEBT
;   < MORE >  FIRE: NEW TOWN
;
; Left or right is the report card, with the charts and the codes round it,
; and fire on any of those comes back here. Fire here is the title screen.
        SUBROUTINE
EndInput
        cmp #END_SHOWN
        bne .stay
        lda BLINK
        cmp #END_HOLD
        bcs .ready
        inc BLINK
        bcc .stick
.ready  bit btnNew
        bpl .stick
        lda #ROOM_TITLE
        sta nextroom
.stay   clc
        rts
.stick  lda joyNew
        and #$C0
        beq .stay
        lda #0
        sta DX
        sta DY
        lda #1
        sta CARD
        clc
        rts

        SUBROUTINE
EndStep cmp #END_TEXT
        beq .text
        bcs .ret
        ldx DX
        inc DX
        cpx #11
        bcc .dark
        jsr ChNext
        sta BLINK
        ldx #11
.dark   jmp ColClear
.ret    rts
.text   lda DX
        inc DX
        cmp #8
        bcs .year
        lsr
        tay
        lda EndRow,y
        sta trow
        lda #0
        bcc .left
        lda #12
.left   sta tcol
        sta tptr                ; the line x 24, and the half
        tya
        asl
        asl
        asl
        sta tptr+1
        asl
        adc tptr+1              ; carry is clear
        adc tptr
        adc #<EndText
        sta tptr
        lda #>EndText
        adc #0
        sta tptr+1
        lda #12
        sta tlen
        jmp DrawStr
.year   jsr ChNext
        lda #" "
        sta DIG
        sta DIG+3
        ldx #"0"
        lda YEAR
.ten    cmp #10
        bcc .units
        sbc #10
        inx
        bne .ten
.units  ora #"0"
        cpx #"0"
        bne .two
        sta DIG+1               ; one figure
        lda #" "
        bne .last
.two    stx DIG+1
.last   sta DIG+2
        lda #16
        sta trow
        lda #12
        sta tcol
        lda #4
        sta tlen
        lda #DIG
        sta tptr
        lda #0
        sta tptr+1
        jmp DrawStr
EndRow  .byte 16, 32, ST_ROW, KN_ROW
        include "charts.inc"
