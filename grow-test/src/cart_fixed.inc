; This cartridge's routines for the fixed slice: the ones that must run
; while cartridge RAM is in the window, when no room's code is.

; PutTile: the 8 rows in tbuf to the square at column X (0-11), row Y (0-7)
; of the picture.
        SUBROUTINE
PutTile lda ColWLo,x
        sta wp
        lda ColWHi,x
        sta wp+1
        tya
        asl
        asl
        asl
        eor #$FF
        sec
        adc #79                 ; 79 - row x 8: the kernel counts down
        tay
        lda #RAM_PIC
        sta $3E
        ldx #0
.row    lda tbuf,x
        sta (wp),y              ; never crosses a page: the kit's columns are laid so
        dey
        inx
        cpx #8
        bne .row
        lda curslice
        sta $3F
        rts

; LotRd: A = the lot at lp. LotWr: A to the lot at lpw. Y is 0, so neither
; index crosses a page.
        SUBROUTINE
LotRd   ldx #RAM_WORLD
        stx $3E
        ldy #0
        lda (lp),y
        ldx curslice
        stx $3F
        rts

LotWr   ldx #RAM_WORLD
        stx $3E
        ldy #0
        sta (lpw),y
        ldx curslice
        stx $3F
        rts

; SimCall: one step of the rules, which live in a slice of their own. The
; block's room calls it and gets its own slice back.
SimCall lda #SL_SIM
        sta curslice
        sta $3F
        jsr SimLot
        lda #SL_BLOCK
        sta curslice
        sta $3F
        rts

; TextCall: half a line of text. The text and its words live with the rules.
TextCall
        lda #SL_SIM
        sta curslice
        sta $3F
        jsr BlockText
        lda #SL_BLOCK
        sta curslice
        sta $3F
        rts

; CardCall: one piece of the report card, which has a slice of its own.
CardCall
        lda #SL_CARD
        sta curslice
        sta $3F
        jsr CardStep
        lda #SL_BLOCK
        sta curslice
        sta $3F
        rts

; The town's kept numbers: what the report card needs from the last year's
; end. They sit after the world in its RAM bank, since the console's own
; memory is full. StatRd: A = number X. StatWr: A to number X.
        SUBROUTINE
StatRd  ldy #RAM_WORLD
        sty $3E
        lda STATS,x
        ldy curslice
        sty $3F
        rts

StatWr  ldy #RAM_WORLD
        sty $3E
        sta STATS+$400,x
        ldy curslice
        sty $3F
        rts

; ColClear: darken rows 0 to 63 of column strip X (0-11) of the picture.
; A line of text is 6 rows of each 8, so text laid over a block would leave
; two rows of the block showing under every line.
        SUBROUTINE
ColClear
        lda ColWLo,x
        sta wp
        lda ColWHi,x
        sta wp+1
        lda #RAM_PIC
        sta $3E
        ldy #79                 ; row 0: the kernel counts down
        lda #0
.row    sta (wp),y              ; never crosses a page: the kit's columns are laid so
        dey
        cpy #16
        bcs .row
        lda curslice
        sta $3F
        rts
