; This cartridge's routines for the fixed slice: the board's display
; routine, and the ones that must run while cartridge RAM is in the window.

; DLINE turn, row, colour: one TV line of playfield, read from cartridge
; RAM. turn is 0 for the built lines and 6 for the land's.
; Y is the row of lots times 7; row, 0 to 6, is added to it.
; The playfield is 40 blocks: PF0, PF1 and PF2 for the left 20, then the
; same three again for the right 20, each stored after the beam has passed
; its left showing and before its right. The stores end at cycles 14, 21
; and 28, then 35, 42 and 53. A strip never crosses a page, so the timing
; is the same on every line. The colour is read from a table here, in the
; fixed slice: the RAM is in the other window.
        MAC STRIP
        lda DL + [[{1}]/4]*256 + [[{1}]%4]*56 + {2},y
        ENDM
        MAC DLINE
        sta WSYNC
        lda {3}
        sta COLUPF
        STRIP {1}+0, {2}
        sta PF0
        STRIP {1}+1, {2}
        sta PF1
        STRIP {1}+2, {2}
        sta PF2
        STRIP {1}+3, {2}
        sta PF0
        STRIP {1}+4, {2}
        sta PF1
        nop
        nop
        STRIP {1}+5, {2}
        sta PF2
        ENDM
        MAC DROW
        DLINE 0, {1}, BuiltCol+{1}
        DLINE 6, {1}, LandCol+{1}
        ENDM
; TLINE: one line of the row of tools, read from the room's slice.
        MAC TLINE
        sta WSYNC
        lda HudA,y
        sta PF0
        lda HudB,y
        sta PF1
        lda HudC,y
        sta PF2
        nop
        lda HudD,y
        sta PF0                 ; ends at cycle 30
        nop
        nop
        lda HudE,y
        sta PF1                 ; 41
        nop
        nop
        lda HudF,y
        sta PF2                 ; 52
        ENDM

; ColKernel: 4 dark lines, the board's 128 lines, 16 a row of lots (2 dark
; and 14 of picture), and 27 below: the row of tools. Entered in the blank line before the picture.
; The cursor is player 0, twice its width, which is a lot's: it is lit
; behind the picture for the 16 lines of the cursor's row. BoardWork put it
; at the cursor's column while the picture was off.
        SUBROUTINE
ColKernel
        lda #$05                ; player 0 twice as wide
        sta NUSIZ0
        lda #$14                ; the playfield in front of the players
        sta CTRLPF
        lda #COL_CURSOR
        sta COLUP0
        lda #RAM_DL
        sta $3E
        sta WSYNC
        sta WSYNC
        sta WSYNC
        ldy #$F9
.row    sta WSYNC               ; a dark line. The cursor goes on or off here, before
        cpy curprev             ; the line shows, for the row to come
        beq .on
        lda #0
        beq .set
.on     lda #$FF
.set    sta GRP0
        lda #0
        sta PF0
        sta PF1
        sta PF2
        tya
        clc
        adc #7
        tay
        cpy #56
        bne .more
        jmp .end
.more   sta WSYNC               ; and another
        DROW 0
        DROW 1
        DROW 2
        DROW 3
        DROW 4
        DROW 5
        DROW 6
        jmp .row
.end    lda curslice            ; the tools' pictures are in the room's slice
        sta $3F
        lda #COL_HUD
        sta COLUPF
        ldy hudy
        ldx #8
.band   TLINE
        TLINE
        iny
        dex
        bne .band
        sta WSYNC
        lda #0
        sta PF0
        sta PF1
        sta PF2
        ldx #11
.tail   sta WSYNC
        dex
        bne .tail
        lda #$10                ; as the kit left them
        sta CTRLPF
        lda #6
        sta NUSIZ0
        lda #CURSOR_COL
        sta COLUPF
        lda #CELL_COL
        sta COLUP0
        jmp HiEnd               ; the kit ends this line and draws one more, dark

; PutLot: the lot in pbuf to the lines. preg, prow and pkeep say where.
        SUBROUTINE
PutLot  lda #RAM_DL
        sta $3E
        ldx #1
.fam    stx pfam
        lda FamBase,x
        clc
        adc preg
        tax
        lda RegLo,x
        sta rp
        sta wp
        lda RegHi,x
        ora #>DL
        sta rp+1
        ora #>(DLW-DL)
        sta wp+1
        ldx pfam
        lda FamEnd,x
        tax
        lda prow
        clc
        adc #6
        tay
        lda #7
        sta pcnt
.k      lda (rp),y
        and pkeep
        ora pbuf,x
        sta (wp),y
        dey
        dex
        dec pcnt
        bne .k
        ldx pfam
        dex
        bpl .fam
        lda curslice
        sta $3F
        rts

FamBase .byte 0, 6
FamEnd  .byte 6, 13
; Where each strip starts in the bank: four to a page, 56 apart.
RegLo   .byte 0,56,112,168, 0,56,112,168, 0,56,112,168
RegHi   .byte 0,0,0,0, 1,1,1,1, 2,2,2,2
; The colours of a picture's seven rows: the built line, and the land's.
BuiltCol .byte $36, $38, $2A, $2C, $1C, $1C, $1E
LandCol  .byte $C6, $C8, $C8, $C6, $84, $86, $88

; BoardRd: A = lot X of the board. BoardWr: A to lot X. Both keep X.
        SUBROUTINE
BoardRd ldy #RAM_DL
        sty $3E
        lda BRD,x
        ldy curslice
        sty $3F
        rts

BoardWr ldy #RAM_DL
        sty $3E
        sta BRDW,x
        ldy curslice
        sty $3F
        rts
