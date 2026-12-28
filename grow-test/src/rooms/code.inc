; The code's page: the town's report as a QR code, for a phone to take to the
; web page. It comes after the charts, and is the kit's room 3, so that it
; can have a kernel of its own. The town's variables stay as they are.
;
; tools/send.py makes the same code in Python. What it says is packed by
; pack.inc, in the next slice. Then the squares: the code of an empty message
; is copied to the picture's RAM, and every 1 in the message turns one square
; over. The code is on show while that is done, so it can be seen to settle.
;
; The kernel is the QR test's: the two players, three copies of each side by
; side, with new shapes stored as the beam crosses. 48 dots, steady. A square
; is one dot wide and two TV lines high. The squares are the picture's first
; six strips, rows 19 to 63. The loop that shows them has to run with that RAM
; in the window, so it is copied to a strip that is not in use, at the same
; address as it has here: what comes before and after it runs from the ROM.
QR_LIGHT = $0E
QR_DARK  = 0
QR_ABOVE = 16                   ; light lines above and below the code
QR_BELOW = 16
QR_Y0    = 16                   ; the bottom row of squares, as the kit's strips count
Q_STEPS  = 10                   ; squares walked at a time
Q_PIECE  = 15                   ; bytes copied at a time
Q_TURNS  = 6                    ; after the final grade this page stays for this many times 256 frames
        IF QR_ABOVE + QR_BELOW + 2*QR_N + 6 != 128
            ECHO "the code's kernel has 128 lines"
            ERR
        ENDIF

        SUBROUTINE
CodeWork
        cmp #0
        bne .units
        jsr CdInput
.units  ldx QST
        lda INTIM
        bmi .out
        cmp CdNeed,x
        bcc .out
        cpx #QS_MOST
        bcc .copy
        cpx #QS_WALK
        bcc HopPack
        beq .walk
        cpx #QS_LEAVE
        bcc .out                ; it is all there
        bne HopTown
        jsr CdLeave
        lda room
        cmp #ROOM_CODE
        beq .units
.out    rts
.copy   jsr CdCopy
        jmp .units
.walk   jsr CdWalk
        jmp .units
CdNeed  .byte 28, 0, 0, 0, 0, 0, 0, 33, 0, 17, 0, 0, 0  ; timer ticks for a piece of each kind: 25.0, 30.5 and 14.4 at most, measured

HopPack jmp HopTo               ; to the next slice
HopTown jmp HopCity             ; and the one after it

; ---------------------------------------------------------------- the stick
        SUBROUTINE
CdInput lda #0
        sta AUDV0
        sta AUDV1
        ldx #S_HOLD             ; RESET held: the title screen, as in the town
        lda btn
        lsr
        bcs .reset
        lda #0
        jsr StatWr
        jmp .on
.reset  jsr StatInc
        jsr StatRd
        cmp #RESET_HOLD
        bcc .on
        lda #ROOM_TITLE
        sta nextroom
        rts
.on     lda QST
        cmp #QS_LEAVE
        beq .ret
        ldx #0
        bit INPT5               ; fire, on either stick: the town
        bpl .go
        bit btnNew
        bmi .go
        lda joyNew
        and #$C0
        beq .auto
        sta QT2
        ldx QST                 ; not while the kernel is on its way to the RAM
        beq .ret
        ldx #S_CHFIN            ; the pages turn no more by themselves
        lda #0
        jsr StatWr
        ldx #S_CPARTS
        jsr StatRd
        and #$7F
        sta QT
        ldx #S_CPAGE
        jsr StatRd
        tax
        bit QT2
        bmi .right
        dex                     ; left: the code before, or the last chart
        bpl .page
        ldx #2
        bne .go
.right  lda QST                 ; right: the next, when the town is packed
        cmp #QS_CITY
        bcc .free
        bne .ret
        txa
        bne .ret
        inx                     ; it is being packed under the report: that goes on
        lda QK
        jmp .turn
.free   txa
        beq .next
        cpx QT
        bcc .next
        ldx #1                  ; and after the last the report card
        bne .go
.next   inx
.page   lda #0
.turn   sta QK
        txa
        ldx #S_CPAGE
        jsr StatWr
        lda #QS_WORDS
        sta QST
        lda #0
        sta QI
        rts
.go     stx QTO
        lda #QS_LEAVE
        sta QST
        lda #0
        sta QI
.ret    rts
.auto   lda QST
        cmp #QS_DONE
        bne .ret
        ldx #S_CHFIN
        jsr StatRd
        lsr
        bcc .ret
        inc BLINK
        bne .ret
        inc QTURN
        lda QTURN
        cmp #Q_TURNS
        bcc .ret
        ldx #3
        bne .go

; Away from here: the picture is darkened first, a strip a piece, so that
; the code's squares and the kernel are never seen as the town's.
        SUBROUTINE
CdLeave ldx QI
        cpx #12
        bcs CdGo
        inc QI
        jmp ColClear
CdGo    ldx #0                  ; what these bytes were for in the block's room
        stx DX
        stx DY
        stx QN
        stx FDOWN
        inx
        stx RPT
        stx BLINK
        lda #$8F                ; the second stick was all pushed: nothing is new until it is let go
        sta J1
        lda #$3F                ; the block's text is all to draw
        sta TD
        ldx QTO
        lda #0
        sta SND
        cpx #2
        bne .card
        lda #CHPAGES-2          ; the last chart
        ldx #S_CHART
        jsr StatWr
        ldx #2
.card   lda CdCards,x
        bne .to
        ldx DEBT                ; from a bankrupt town's code fire is the way to its end
        cpx #2
        bcc .to
        lda #END_FIRST
.to     sta CARD
        lda #ROOM_BLOCK
        sta room
        rts
CdCards .byte 0, 1, CH_FIRST, FIN_CLEAR

; ---------------------------------------------------------------- the squares
; CdCopy: Q_PIECE bytes of the empty code, a strip after another, and then
; of the kernel. QK is the strip and QI how far down it.
        SUBROUTINE
CdCopy  ldx QK
        lda CdFromLo,x
        sta QF0
        lda CdFromHi,x
        sta QF0+1
        lda #Q_PIECE
        sta QCNT
.b      ldx QK
        clc
        lda CdToLo,x
        adc QI
        sta lp
        lda CdToHi,x
        sta lp+1
        lda #RAM_PIC
        sta lb
        ldy QI
        inc QI
        lda (QF0),y
        jsr LotWr
        dec QCNT
        bne .b
        lda QI
        ldx QK
        cmp CdLong,x
        bcc .out
        lda #0
        sta QI
        inc QK
        cpx #6
        bcc .out
        inc QST                 ; QS_MOST: the report. A code of the town's own is packed already
        ldx #S_CPAGE
        jsr StatRd
        tax
        beq .out
        lda #QS_PART
        sta QST
.out    rts
CdFromLo .byte <QBase0, <QBase1, <QBase2, <QBase3, <QBase4, <QBase5, <CdLoop
CdFromHi .byte >QBase0, >QBase1, >QBase2, >QBase3, >QBase4, >QBase5, >CdLoop
CdToLo  .byte <(COL0+QR_Y0), <(COL1+QR_Y0), <(COL2+QR_Y0), <(COL3+QR_Y0), <(COL4+QR_Y0), <(COL5+QR_Y0), <CdLoop
CdToHi  .byte >(COL0+QR_Y0), >(COL1+QR_Y0), >(COL2+QR_Y0), >(COL3+QR_Y0), >(COL4+QR_Y0), >(COL5+QR_Y0), >CdLoop
CdLong  .byte QR_N, QR_N, QR_N, QR_N, QR_N, QR_N, 60

; ---------------------------------------------------------------- the picture
        SUBROUTINE
CodeKernel
        lda QST
        beq .dark               ; nothing to show yet
        cmp #QS_LEAVE
        bne .show
.dark   ldx #129                ; the kit's blank line over the text is in it
.d      sta WSYNC
        dex
        bne .d
        jmp HiTail
.show   sta WSYNC               ; three dark lines, to put the players side by side
        lda #3                  ; three copies of each, close together
        sta NUSIZ0
        sta NUSIZ1
        sta VDELP0
        sta VDELP1
        lda #QR_DARK
        sta COLUP0
        sta COLUP1
        lda #$10
        sta HMP0
        lda #$20
        sta HMP1
        sta WSYNC
        ldx #6                  ; 2
.wait   dex                     ; 5 a turn, less 1: 29
        bne .wait               ; 31
        IF (>.wait) != (>*)
            ECHO "the code's players are placed by a loop that crosses a page"
            ERR
        ENDIF
        nop                     ; 33
        nop                     ; 35
        nop                     ; 37
        sta RESP0               ; 40
        sta RESP1               ; 43: 48 dots from dot 56
        sta WSYNC
        sta HMOVE
        ldx #QR_ABOVE
        lda #QR_LIGHT
.above  sta WSYNC
        sta COLUBK
        dex
        bne .above
        jmp CdIn

        ds [$F310 - 8 - *], $FF       ; the loop is where a strip of the picture is, clear of the text's rows
CdIn    ldy #QR_N-1             ; 2 bytes
        lda #2*QR_N-1           ; 2
        sta QLINE               ; 2
        stx $3E                 ; 2: X is 0, the picture's bank
CdLoop  sta WSYNC               ; from here to the sta $3F it runs in the RAM
        lda COL0+QR_Y0,y        ; 4
        sta GRP0                ; 7, waits: VDELP0
        lda COL1+QR_Y0,y        ; 11
        sta GRP1                ; 14, and the first strip shows
        lda COL2+QR_Y0,y        ; 18
        sta GRP0                ; 21, and the second
        lda COL3+QR_Y0,y        ; 25
        sta QHOLD               ; 28
        ldx COL4+QR_Y0,y        ; 32
        lda COL5+QR_Y0,y        ; 36
        tay                     ; 38
        lda QHOLD               ; 41
        sta GRP1                ; 44, the third
        stx GRP0                ; 47, the fourth
        sty GRP1                ; 50, the fifth
        sta GRP0                ; 53, the sixth
        dec QLINE               ; 58
        bmi .out                ; 60
        lda QLINE               ; 63
        lsr                     ; 65: two lines to a square
        tay                     ; 67
        bpl CdLoop              ; 70
.out    lda #SL_CODE
        sta $3F                 ; and from here in the ROM again
CdOut   sta WSYNC
        lda #0
        sta GRP0
        sta GRP1
        sta GRP0
        sta VDELP0
        sta VDELP1
        ldx #QR_BELOW           ; one more, the kit's blank line over the text
.below  sta WSYNC
        dex
        bne .below
        ldx #0                  ; three dark lines, to put them back where the kit has them
        ldy flicker
        beq .even
        lda frame
        and #1
        tax
.even   sta WSYNC
        lda #0
        sta COLUBK
        lda #6
        sta NUSIZ0
        sta NUSIZ1
        ldy #INFO_COL           ; the first line of text is to be read. The kit sees to the second
        sty COLUP0
        sty COLUP1
        sta WSYNC
        lda PlaceP0,x           ; 4: to the cycle as the kit's Frame has it
        sta HMP0                ; 7
        lda PlaceP1,x           ; 11
        sta HMP1                ; 14
        jsr Return              ; 26
        nop                     ; 28
        nop                     ; 30
        sta RESP0               ; 33
        nop                     ; 35
        sta RESP1               ; 38
        sta WSYNC
        sta HMOVE               ; 3
        jsr Return              ; 15: the HM registers are left alone for 24 cycles
        jsr Return              ; 27
        sta HMCLR               ; 30
        jmp HiTail
        IF (CdLoop != $F310) || ((CdOut - CdLoop) > 60)
            ECHO "the code's loop is not where its copy goes"
            ERR
        ENDIF

; CdWalk: Q_STEPS squares further. Byte QK of the code goes to eight squares:
; QB has its bits and QCNT is how many are left. The bytes of the message's
; two blocks take turns, and then those of their correction. The walk goes up
; the right two columns and down the next two, right square and then left, and
; steps over the squares that are fixed.
        SUBROUTINE
CdWalk  lda #Q_STEPS
        sta QT
        lda QK
        ora QCNT
        bne .step
        jsr CdPair              ; the first: pack.inc has set where the walk starts
.step   lda QCNT
        bne .square
        lda QK                  ; the next byte
        cmp #2*QR_BLOCK
        bcs .fix
        lsr                     ; carry: the second block
        bcc .at
        adc #QR_BLOCK-1
        bne .at
.fix    sbc #2*QR_BLOCK
        lsr
        bcc .f1
        adc #QR_EC-1
.f1     clc
        adc #2*QR_BLOCK
.at     sta lp
        lda #>STATS
        sta lp+1
        lda #RAM_MSG
        sta lb
        jsr LotRd
        sta QB
        lda #8
        sta QCNT
.square ldy QROW
        lda QS
        bne .left
        inc QS
        lda (QF0),y
        and QM0
        bne .more
        ldx #0
        jsr CdPut
        jmp .more
.left   lda (QF1),y
        and QM1
        bne .fixed
        ldx #2
        jsr CdPut
.fixed  dec QS
        lda QDIR                ; on a row
        bne .down
        inc QROW
        lda QROW
        cmp #QR_N
        bcc .more
        dec QROW
        bcs .pair
.down   dec QROW
        bpl .more
        inc QROW
.pair   lda QDIR
        eor #1
        sta QDIR
        dec QC
        dec QC
        lda QC
        cmp #6                  ; the column of the dotted line is no pair's
        bne .p
        dec QC
.p      jsr CdPair
.more   lda QCNT
        bne .on
        inc QK
        lda QK
        cmp #2*(QR_BLOCK+QR_EC)
        bcs .end
.on     dec QT
        beq .out
        jmp .step
.out    rts
.end    lda #0
        sta BLINK
        sta QTURN
        inc QST                 ; QS_DONE
        ldx #S_CPAGE            ; the report: the town may be packed while it is on show,
        jsr StatRd              ; if it is not yet, and the pages do not turn by themselves
        sta QT
        inx                     ; S_CPARTS
        jsr StatRd
        ora QT
        sta QT
        ldx #S_CHFIN
        jsr StatRd
        ora QT
        bne .still
        sta QI
        sta QK
        lda #QS_CITY
        sta QST
.still  rts

; The next bit of the byte to the square in row Y, X = 0 for the right column and 2 for the left.
CdPut   dec QCNT
        asl QB
        bcc .same
        tya
        adc #QR_Y0-1            ; carry is set
        tay
        lda QR0,x
        sta wp
        sta lp
        lda QR0+1,x
        sta wp+1
        and #$FB                ; the same bytes where they are read
        sta lp+1
        txa
        lsr
        tax
        lda QM0,x
        sta tbuf
        ldx #1
        jmp MapRows
.same   rts

; CdPair: where columns QC and QC-1 are.
        SUBROUTINE
CdPair  ldx #0
        ldy QC
        iny                     ; the code starts at dot QR_DOT
        tya
        jsr .one
        ldx #2
        lda QC
.one    pha
        lsr
        lsr
        lsr
        tay
        lda ColWLo,y
        sta QR0,x
        lda ColWHi,y
        sta QR0+1,x
        lda CdFixLo,y
        sta QF0,x
        lda CdFixHi,y
        sta QF0+1,x
        txa
        lsr
        tax
        pla
        and #7
        tay
        lda BitMask,y
        sta QM0,x
        rts
        IF QR_DOT != 1
            ECHO "CdPair has the code at dot 1"
            ERR
        ENDIF
CdFixLo .byte <QFix0, <QFix1, <QFix2, <QFix3, <QFix4, <QFix5
CdFixHi .byte >QFix0, >QFix1, >QFix2, >QFix3, >QFix4, >QFix5

        QR_BASE_TABLE
        QR_FIXED_TABLE

; HopTo: to the next slice, or back: the same bytes are at this address in
; both. The write changes the slice, and the jmp is read from the other.
        ECHO "slice 9, the code's page:", [$F7EE - *]d, "bytes free"
        ds [$F7EE - *], $FF
HopCity lda #SL_CITY
        sta curslice
        sta $3F
        jmp CityWork
HopTo   lda #SL_PACK
        sta curslice
        sta $3F
        jmp PackWork
