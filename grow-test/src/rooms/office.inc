; The town office's slice: the controls while the office, the report card or
; the survey map is up, and the office's own drawing. The block's room calls
; the slice's start, with X = 0 once a frame for the controls. It was in the
; block's own slice until that was full. In the office
; the stick chooses a line: on the tax line left and right move the rate, on
; the map's line what the map shows, on the pace's line the pace; fire
; opens the card or the map, or goes back. On the card, fire puts the block
; back. On the map, once it is drawn, the stick moves the block's mark from
; block to block and fire goes to the block marked.
;
; Carry comes back set when the block is to be drawn again.
O_REPORT        = 1             ; the office's lines: 0 is the tax
O_MAP           = 2
O_PACE          = 3
O_NEW           = 4             ; a new town, if left and right have made it say YES
O_BACK          = 5
NSHOWS          = 5             ; what the map shows: plain, or the blocks a service serves
; The slice's start. X = 0: the stick. Otherwise a piece of the office to draw.
OfficeEntry
        txa
        beq CardInput
        dex
        bne .snap
        jmp OfficeStep
.snap   jmp SnapDue
        SUBROUTINE
CardInput
        lda #0                  ; no tune while the town waits
        sta AUDV1
        lda CARD
        bpl .notmap
        jmp MapInput
.notmap cmp #OFFICE_FIRST
        bcs .office
        lda btnNew
        bpl .turn
.back   lda DEBT                ; the town again, or a bankrupt one's end
        cmp #2
        lda #0
        bcc .town
        sta DX
        lda #END_FIRST
        clc
        bcc .put
.town   sec
.put    sta CARD
        rts
.turn   lda joyNew              ; right and left on the report card: the charts, whose slice
        and #$C0                ; sees to the rest (years.inc)
        beq .stay
        asl
        lda #CH_OPEN            ; 1 more for right
        adc #0
        sta CARD
.stay   clc
        rts
.office cmp #OFFICE_SHOWN       ; the town office, once it is drawn: DX is the line marked
        bne .stay
        lda btnNew
        bpl .ostick
        ldx DX                  ; fire: the tax line and the pace's do nothing,
        beq .stay
        cpx #O_PACE
        beq .stay
        bcc .opens
        cpx #O_BACK             ; the last goes back to the town,
        beq .back
        ldx #S_SURE             ; NEW TOWN goes to the title screen, but only from YES,
        jsr StatRd
        lsr
        bcc .stay
        lda #ROOM_TITLE
        sta nextroom
        clc
        rts
.opens
        lda #0
        sta DX
        sta DY
        lda #1                  ; and between them the report card
        cpx #O_REPORT
        beq .open
        lda #MAP_FIRST          ; and the survey map
.open   sta CARD
        clc
        rts
.ostick lda joyNew
        beq .stay
        and #$20                ; down and up move the mark
        beq .oup
        lda DX
        cmp #O_BACK
        bcs .oup
        inc DX
.oup    lda joyNew
        and #$10
        beq .oline
        lda DX
        beq .oline
        dec DX
.oline  lda #0                  ; NEW TOWN says NO until right is pushed on it, and
        ldx DX                  ; again after any other push
        cpx #O_NEW
        bne .sure
        ldx joyNew
        cpx #$80
        bne .sure
        lda #1
.sure   ldx #S_SURE
        jsr StatWr
        ldx DX                  ; right and left: on the tax line they move the rate,
        bne .omap
        lda DEBT                ; unless the town is bankrupt
        cmp #2
        bcs .odraw
        lda joyNew
        bpl .oleft
        lda RATE
        cmp #9
        bcs .oleft
        inc RATE
.oleft  bit joyNew
        bvc .odraw
        lda RATE
        beq .odraw
        dec RATE
.odraw  lda #OFFICE_DYN         ; the marks and the words again
        sta CARD
        clc
        rts
.omap   cpx #O_MAP              ; on the map's line, what the map shows
        bne .opace
        ldx #S_SHOW
        jsr StatRd
        bit joyNew
        bpl .mleft
        cmp #NSHOWS-1
        bcs .mleft
        adc #1                  ; carry is clear
.mleft  bit joyNew
        bvc .mkeep
        cmp #0
        beq .mkeep
        sbc #1                  ; carry is set: cmp #0 left it so
.mkeep  ldx #S_SHOW
        jsr StatWr
        jmp .odraw
.opace  cpx #O_PACE             ; and on the pace's line, the pace: SPEED is the frames a
        bne .odraw              ; month takes at least, so right halves it
        lda joyNew
        bpl .pleft
        lda SPEED
        cmp #B_SPEED/2+1
        bcc .pleft
        lsr SPEED
.pleft  bit joyNew
        bvc .odraw
        lda SPEED
        cmp #B_SPEED*2
        bcs .odraw
        asl SPEED
        bne .odraw              ; always

        SUBROUTINE
MapInput
        cmp #MAP_SHOWN
        bne .stay
        lda btnNew
        bpl .blink
        lda #0                  ; fire: to the block marked
        sta CARD
        sec
        rts
.stay   clc
        rts
.blink  inc BLINK               ; the mark blinks: it is on while bit 4 is 0
        lda BLINK
        and #$0F
        bne .stick
        lda #0                  ; turn it over, and go on at .stick
        beq .mark
.stick  lda joyNew
        beq .stay
        lda BLINK
        and #$10
        bne .off
        lda #1                  ; off, where it was, and go on at .off
        bne .mark
.off    lda joyNew
        bpl .nr
        lda BX
        cmp #NBX-1
        bcs .nr
        inc BX
.nr     bit joyNew
        bvc .nl
        lda BX
        beq .nl
        dec BX
.nl     lda joyNew
        and #$20
        beq .nd
        lda BY
        cmp #NBY-1
        bcs .nd
        inc BY
.nd     lda joyNew
        and #$10
        beq .nu
        lda BY
        beq .nu
        dec BY
.nu     lda #2                  ; and on, where it is
.mark   sta WY                  ; the mark is turned over here and nowhere else, and WY
        MAPMARK BX              ; says where to go on: the stack has no room for a call
        ldx WY
        bne .not0
        jmp .stick
.not0   dex
        bne .moved
        jmp .off
.moved  lda #1
        sta BLINK
        lda #MAP_NAME           ; the block's name again
        sta CARD
        clc
        rts

; The town office: what the OFFICE tool opens, so that the strip of tools
; holds only things to build.
;
;   TOWN OFFICE   RIVER BEND        the land: its name, or LAND NO. 137
;     > TAX RATE      5%            left and right change it
;       REPORT CARD
;       SURVEY MAP  PLAIN           left and right: plain, or the blocks a service serves
;       PACE        NORMAL          left and right: slow, normal, fast
;       NEW TOWN    NO              right for YES, then fire: the title screen
;       BACK TO TOWN
;
;   MONEY           BY YR 25        the focus chosen on the title screen, and when the final
;                                   grade comes; then FINAL and the grade
;
; CARD from OFFICE_FIRST: 12 pieces darken the block's picture, 14 are the
; half lines (office.inc, written by tools/town.py), 3 the focus's line, then from OFFICE_DYN
; the six marks, the rate, what the map shows, the pace, NEW TOWN's word and the land's number. At OFFICE_SHOWN the block's room reads the
; stick (block.inc, CardInput), and sets CARD back to OFFICE_DYN to draw
; the marks and the rate again. DX is the line marked.
OFFICE_FIRST    = $40
OFFICE_DYN      = OFFICE_FIRST + 29
OFFICE_SHOWN    = OFFICE_FIRST + 40

        SUBROUTINE
OfficeStep
        lda CARD
        cmp #FIN_FIRST
        bcc .office
        jmp FinStep
.office inc CARD
        and #$3F
        tax
        cpx #12
        bcs .lines
        jmp ColClear
.lines  sbc #12                 ; carry is set
        tax
        cpx #14
        bcs .marks
        cpx #1
        bne .half
        jmp OfficeLand
.half   lsr
        tay
        lda OfficeRow,y
        sta trow
        txa
        and #1
        beq .left
        lda #12
.left   sta tcol
        txa
        jsr Twelve              ; the piece x 12, and carry clear
        adc #<OfficeLines
        sta tptr
        lda #>OfficeLines
        adc #0
        sta tptr+1
        lda #12
        sta tlen
        jmp DrawStr
.marks  sbc #14                 ; carry is set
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
FocusStr
        ldx #S_FOCUS
        jsr StatRd
        jsr Twelve              ; x 12, and carry clear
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
        lda OGrades-1,x
        eor #$FF
        sta DIG+1
        lda #" "
        sta DIG
        lda #22
        sta tcol
        lda #2
        jmp OfficeZp
.fnone  rts
.marks2 sbc #3                  ; carry is set
        cmp #6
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
        jmp OfficeZp
.rate   bne .words
        lda RATE
        ora #"0"
        sta DIG
        lda #"%"
        sta DIG+1
        lda OfficeRow+1
        sta trow
        lda #18
        sta tcol
        lda #2
        jmp OfficeZp
.words  cmp #8                  ; what the map shows, the pace, NEW TOWN's NO or YES: six
        beq .pace               ; characters each
        bcc .show
        cmp #9
        bne .num
        ldx #S_SURE
        jsr StatRd
        clc
        adc #8                  ; after the paces and the services
        ldy OfficeRow+5
        bne .word               ; always
.num
        jmp OfficeNum           ; and last the land's number, if it has one
.show
        ldx #S_SHOW
        jsr StatRd
        clc
        adc #3                  ; after the three paces
        ldy OfficeRow+3
        bne .word               ; always
.pace   lda #0                  ; SPEED is the frames a month takes: twice, once or half B_SPEED
        ldx SPEED
        cpx #B_SPEED+1
        bcs .prow
        lda #1
        cpx #B_SPEED
        bcs .prow
        lda #2
.prow   ldy OfficeRow+4
.word   sty trow
        asl
        sta WX                  ; x 6
        asl
        clc
        adc WX
        adc #<OfficeWords       ; carry is clear
        sta tptr
        lda #>OfficeWords
        adc #0
        sta tptr+1
        lda #16
        sta tcol
        lda #6
        sta tlen
        jmp DrawStr

; The land, on the first line: its name, or LAND NO. and (OfficeNum) its number.
        SUBROUTINE
OfficeLand
        lda #0
        sta trow
        lda #12
        sta tcol
        sta tlen
        ldx #S_LAND
        jsr StatRd
        jsr Twelve              ; x 12, and carry clear
        adc #<OfficeLands
        sta tptr
        lda #>OfficeLands
        adc #0
        sta tptr+1
        jmp DrawStr
OfficeNum
        ldx #S_LAND
        jsr StatRd
        cmp #L_RANDOM
        bne .named
        ldx #S_LNUM
        jsr StatRd
        ldx #"0"
.hund   cmp #100
        bcc .tens
        sbc #100
        inx
        bne .hund
.tens   stx DIG+1
        ldx #"0"
.ten    cmp #10
        bcc .units
        sbc #10
        inx
        bne .ten
.units  stx DIG+2
        ora #"0"
        sta DIG+3
        lda #" "
        sta DIG
        lda #0
        sta trow
        lda #20                 ; text starts on an even column
        sta tcol
        lda #4
; OfficeZp: draw A characters from DIG at tcol.
OfficeZp
        sta tlen
        lda #DIG
        sta tptr
        lda #0
        sta tptr+1
        jmp DrawStr
.named  rts

; Twelve: A x 12, for A up to 21. Carry comes back clear.
Twelve  asl
        asl
        sta WX
        asl
        adc WX
        rts

; The grades' letters, every bit turned over. Three plain copies of ABCDF in
; the ROM made Stella take it for a CDF cartridge when opened as a file, and
; it did not start: Stella counts the letters CDF, and three is its mark.
OGrades     .byte "A"^$FF, "B"^$FF, "C"^$FF, "D"^$FF, "F"^$FF
OfficeRow   .byte 0, 8, 16, 24, 32, 40, 48
OfficeWords .byte "SLOW  ", "NORMAL", "FAST  ", "PLAIN ", "PARKS ", "SAFETY", "SCHOOL", "HEALTH", "NO    ", "YES   "
        include "office.inc"

; ---------------------------------------------------------------- the town as it was
; As years SNAP_Y1 and SNAP_Y2 start, and when the final grade is given, a
; picture of the whole town is kept: the survey map's dots, a bit a lot, 768
; bytes in a RAM bank of its own (RAM_SNAP on). A byte is at 64 x its column
; strip + its row. MapByte makes the 8 dots (and writes them to the one byte
; of the picture's RAM bank that nothing shows, $FF of its first page).
;
; SnapDue: the block's room asks, at a month's start in those two years.
; Carry comes back set while a picture is being taken: the town waits.
        SUBROUTINE
SnapDue ldx #S_SNAPN
        jsr StatRd
        sta DIG+3               ; which picture this would be
        lda YEAR
        cmp #SNAP_Y1
        beq .first
        lda DIG+3
        cmp #1
        beq .more
.none   clc
        rts
.first  lda DIG+3
        bne .none
.more   TIME_LEFT B_SNAP_TICKS
        bcc .busy
        jsr SnapByte
        bcc .more
        ldx #S_SNAPN
        jsr StatInc
.busy   sec
        rts

; SnapByte: the next byte of picture DIG+3. Carry set: that was the last.
        SUBROUTINE
SnapByte
        ldx #S_SNAPX
        jsr StatRd
        sta DIG
        inx
        jsr StatRd
        sta DIG+1
        sta WY
        and #7
        tay
        lda DIG
        asl
        asl
        asl                     ; 8 lots a byte. Carry is clear
        adc SimRowLo,y
        sta lp
        lda SimRowHi,y
        adc #0
        sta lp+1
        lda WY                  ; the row of blocks is the RAM bank
        lsr
        lsr
        lsr
        clc
        adc #RAM_WORLD
        sta lb
        lda WY                  ; MapByte writes at 79 - WY from wp: always $F4FF
        clc
        adc #$B0
        sta wp
        lda #$F4
        sta wp+1
        jsr MapByte
        jsr SnapPtr
        lda tbuf
        jsr LotWr
        jsr SnapAdv
        bcc .keep
        lda #0                  ; the next picture starts at the top
        sta DIG+1
        jsr .store
        sec
        rts
.keep   jsr .store
        clc
        rts
.store  ldx #S_SNAPX
        lda DIG
        jsr StatWr
        inx
        lda DIG+1
        jmp StatWr

; SnapPtr: lp and lb for the byte of column strip DIG, row DIG+1, of picture DIG+3.
        SUBROUTINE
SnapPtr lda DIG
        lsr
        lsr
        ora #$F0
        sta lp+1
        lda DIG
        and #3
        tax
        lda SnapSix,x
        ora DIG+1
        sta lp
        lda DIG+3
        clc
        adc #RAM_SNAP
        sta lb
        rts
SnapSix .byte 0, 64, 128, 192

; SnapAdv: on a byte, row by row. Carry set: past the last.
        SUBROUTINE
SnapAdv inc DIG
        lda DIG
        cmp #12
        bcc .no
        lda #0
        sta DIG
        inc DIG+1
        lda DIG+1
        cmp #WORLD_H
.no     rts

; ---------------------------------------------------------------- the final grade's screen
; A month into year GOAL_YEAR the final grade is given, and this comes up in
; place of the block (SimFinal sets CARD to FIN_FIRST). The town waits. It is
; four screens, one after another, each for about four seconds, round and
; round until fire, which puts the block back:
;
;           YEAR 25
;       YOUR FINAL GRADE
;              B
;       FOCUS:  MONEY
;      FIRE: BACK TO TOWN
;
; then the town in years 5, 15 and 25: the pictures kept above, a dot a lot,
; drawn from the top down, with THE TOWN IN YEAR 5 under them.
;
; CARD: FIN_FIRST takes the last picture, two bytes a piece. FIN_CLEAR darkens
; the block, a column strip a piece (DX). FIN_TEXT draws screen S_SLIDE's
; lines, half a line a piece (DX). FIN_DYN draws the grade and the focus on
; the first screen; FIN_DOTS a town's dots on the others, FIN_BYTES bytes a
; piece (DX, DY). At FIN_SHOWN BLINK counts the frames.
FIN_BYTES       = 4

        SUBROUTINE
FinStep cmp #FIN_CLEAR
        bcs .clear
        lda #2
        sta DIG+3
        jsr SnapByte
        bcs .taken
        jsr SnapByte
        bcc .ret
.taken  lda #0
        sta DX
        ldx #S_SLIDE
        jsr StatWr
        inc CARD
.ret    rts
.clear  bne .text
        ldx DX
        cpx #11
        bne .strip
        inc CARD
        lda #0
        sta DX
        beq .dark
.strip  inc DX
.dark   jmp ColClear
.text   cmp #FIN_TEXT
        bne .dyn
        ldx #S_SLIDE
        jsr StatRd
        tax
        lda DX
        cmp FinHalves,x
        bcc .half
        lda #0
        sta DX
        sta DY
        inc CARD
        rts
.half   lsr
        clc
        adc FinLine0,x
        tay
        lda FinRows,y
        sta trow
        lda DX
        and #1
        beq .left
        lda #12
.left   sta tcol
        lda FinLine0,x
        asl
        clc
        adc DX                  ; the half, of them all: 21 at most
        inc DX
        ldy #>FinText
        asl
        asl
        sta WX
        asl
        clc
        adc WX                  ; x 12: 252 at most
        clc
        adc #<FinText
        sta tptr
        bcc .nc
        iny
.nc     sty tptr+1
        lda #12
        sta tlen
        jmp DrawStr
.dyn    cmp #FIN_DYN
        bne .dots
        ldx #S_SLIDE
        jsr StatRd
        tax
        bne .town
        lda DX
        bne .focus
        inc DX
        ldx #S_FINAL            ; the grade
        jsr StatRd
        tax
        lda OGrades-1,x
        eor #$FF
        sta DIG+1
        lda #" "
        sta DIG
        lda #32
        sta trow
        lda #10
        sta tcol
        lda #2
        jmp OfficeZp
.focus  cmp #1
        bne .up
        inc DX
        lda #48                 ; the focus
        sta trow
        lda #12
        sta tcol
        sta tlen
        jmp FocusStr
.town   inc CARD                ; a town: its dots, from the top (DX and DY are 0)
        rts
.dots   cmp #FIN_DOTS
        bne .out
        ldx #S_SLIDE
        jsr StatRd
        sec
        sbc #1
        sta DIG+3
        lda #FIN_BYTES
        sta DIG+2
.byte   lda DX
        sta DIG
        lda DY
        sta DIG+1
        jsr SnapPtr
        jsr LotRd
        sta tbuf
        ldx DX                  ; to the picture: the kernel counts down
        lda #79
        sec
        sbc DY
        clc
        adc ColWLo,x
        sta lp
        lda ColWHi,x
        sta lp+1
        lda #RAM_PIC
        sta lb
        lda tbuf
        jsr LotWr
        jsr SnapAdv
        lda DIG
        sta DX
        lda DIG+1
        sta DY
        bcs .up
        dec DIG+2
        bne .byte
.out    rts
.up     lda #FIN_SHOWN
        sta CARD
        lda #0
        sta BLINK
        rts
