; What is kept as the years go by: each year's numbers for the charts, and
; pictures of the town; and the final grade's screens, which show those. They
; were in the office's slice and the charts' until both were full.
;
; The block's room calls the slice's start, with X = 0 before a month, 1 for a
; piece of the final grade's screens, and 2 when a picture is due.
KeepEntry
        txa
        beq YearKeep
        dex
        bne .snap
        lda CARD
        jmp FinStep
.snap   jmp SnapDue

; ---------------------------------------------------------------- a year ends
; YearKeep: the block's room asks before each month. If a year has ended
; since it last asked, and a bar of the charts stands for it, the year is kept
; now. In a game of 50 or 99 years a bar is two years or four, S_STEP: of the
; years between, only the fires, the floods, the luck, and a loss or a debt go
; into the next bar. The last year, and the one a town goes bankrupt in, always
; have a bar. Carry set: the town goes no further, because it is bankrupt.
YK_ROW  = tbuf+2                ; which bar this is, from 0
        SUBROUTINE
YearKeep
        lda YEAR
        beq .go
        ldx #S_NOTED
        jsr StatRd
        cmp YEAR
        bne .new
.go     lda DEBT
        cmp #2
        rts
.new    lda YEAR
        jsr StatWr
        ldx #S_NEXTY
        jsr StatRd
        tax
        beq .between            ; every bar is there
        cmp YEAR
        beq .keep
        lda DEBT
        cmp #2
        bcs .keep
.between
        ldx #S_THIS
        jsr StatRd
        sta tbuf
        ldx #S_LUCK             ; the year ahead's luck takes the place of what there was
        jsr StatRd
        asl
        asl
        beq .fl
        sta tbuf+1
        lda tbuf
        and #$F3
        ora tbuf+1
        sta tbuf
.fl     lda tbuf                ; and the larger flood stays
        and #3
        cmp FLD
        bcs .owe
        lda tbuf
        and #$FC
        ora FLD
        sta tbuf
.owe    lda tbuf
        ldx NETS
        beq .g1
        ora #$10
.g1     ldx DEBT
        beq .g2
        ora #$20
.g2     ldx #S_THIS
        jsr StatWr
        jmp .go
.keep   ldx #S_STEP             ; the next bar's year
        jsr StatRd
        clc
        adc YEAR
        sta tbuf
        ldx #S_GOALY
        jsr StatRd
        cmp YEAR
        beq .last
        cmp tbuf
        bcc .next               ; the last one's, though it comes sooner
        lda tbuf
        bne .next
.last   lda #0
.next   ldx #S_NEXTY
        jsr StatWr
        ldx #S_HISTN
        jsr StatRd
        sta YK_ROW
        jsr StatInc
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
.ptop   lda KpTopLo,y
        cmp POP
        lda KpTopHi,y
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
.mtop   lda KpTopLo+PTOPS,y
        cmp FUNDS
        lda KpTopHi+PTOPS,y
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
        lda KpAt,x
        adc YK_ROW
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

; ---------------------------------------------------------------- the town as it was
; As years S_SY1 and S_SY2 start, and when the final grade is given, a
; picture of the whole town is kept: the survey map's dots, a bit a lot, 768
; bytes in a RAM bank of its own (RAM_SNAP on). A byte is at 64 x its column
; strip + its row. MapByte makes the 8 dots (and writes them to the one byte
; of the picture's RAM bank that nothing shows, $FF of its first page).
;
; SnapDue: the block's room asks at a month's start in the year S_SNAP. The
; town waits while the picture is taken, and then S_SNAP is the next one's.
        SUBROUTINE
SnapDue ldx #S_SNAPN
        jsr StatRd
        sta DIG+3               ; which picture this is
.more   TIME_LEFT B_SNAP_TICKS
        bcc .busy
        jsr SnapByte
        bcc .more
        ldx #S_SNAPN
        jsr StatInc
        lda DIG+3
        bne .none               ; the second was the last
        ldx #S_SY2
        jsr StatRd
        jmp .next
.none   lda #0
.next   ldx #S_SNAP
        jsr StatWr
.busy   rts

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
; A month into the goal's year the final grade is given, and this comes up in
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
; then the town in years 5, 15 and 25, or the three of a shorter or longer
; game: the pictures kept above, a dot a lot,
; drawn from the top down, with THE TOWN IN YEAR 5 under them.
;
; CARD: FIN_FIRST takes the last picture, two bytes a piece. FIN_CLEAR darkens
; the block, a column strip a piece (DX). FIN_TEXT draws screen S_SLIDE's
; lines, half a line a piece (DX). FIN_DYN draws the grade, the focus and the
; year on the first screen, and the year on the others, and then FIN_DOTS a
; town's dots, FIN_BYTES bytes a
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
        beq .d
        jmp .dots
.d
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
        lda KpGrades-1,x
        eor #$FF
        sta DIG+1
        lda #" "
        sta DIG
        lda #32
        sta trow
        lda #10
        sta tcol
        lda #2
        jmp KeepZp
.focus  cmp #1
        bne .year
        inc DX
        lda #48                 ; the focus
        sta trow
        lda #12
        sta tcol
        sta tlen
        ldx #S_FOCUS
        jsr StatRd
        asl
        asl
        sta WX
        asl
        adc WX                  ; x 12, and carry clear
        adc #<KpFocus
        sta tptr
        lda #>KpFocus
        adc #0
        sta tptr+1
        jmp DrawStr
.year   cmp #2
        beq .y
        jmp .up
.y
        inc DX
        ldx #S_GOALY
        jsr StatRd
        jsr KeepTwo
        lda #8
        sta trow
        lda #12
        sta tcol
        lda #4
        jmp KeepZp
.town   inc CARD                ; a town: its year, and then its dots, from the top (DX and DY are 0)
        txa
        clc
        adc #S_SY1-1
        tax
        jsr StatRd
        jsr KeepTwo
        lda #64
        sta trow
        lda #18                 ; (a space comes first)
        sta tcol
        lda #4
        jmp KeepZp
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

; KeepTwo: A, 1 to 99, as characters in DIG to DIG+3: a space before, and
; one or two after. Four characters, since text starts on an even column.
        SUBROUTINE
KeepTwo ldx #" "
        stx DIG
        stx DIG+2
        stx DIG+3
        ldx #"0"
.ten    cmp #10
        bcc .units
        sbc #10
        inx
        bne .ten
.units  ora #"0"
        cpx #"0"
        bne .two
        sta DIG+1               ; one figure
        rts
.two    stx DIG+1
        sta DIG+2
        rts
; KeepZp: draw A characters from DIG at tcol.
KeepZp  sta tlen
        lda #DIG
        sta tptr
        lda #0
        sta tptr+1
        jmp DrawStr
KpGrades .byte "A"^$FF, "B"^$FF, "C"^$FF, "D"^$FF, "F"^$FF       ; (as OGrades are, and for the same reason)
KpAt    .byte 0, H_YEARS, 2*H_YEARS, 3*H_YEARS, 4*H_YEARS, 5*H_YEARS, 6*H_YEARS, 7*H_YEARS
        .byte 0, H_YEARS, 2*H_YEARS, 3*H_YEARS, 4*H_YEARS, 5*H_YEARS, 6*H_YEARS
        include "keep_tables.inc"
