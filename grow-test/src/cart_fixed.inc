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

; LotRd: A = the lot at lp in RAM bank lb. LotWr: A to that lot. Y is 0,
; so neither index crosses a page.
        SUBROUTINE
LotRd   ldx lb
        stx $3E
        ldy #0
        lda (lp),y
        ldx curslice
        stx $3F
        rts

LotWr   tax
        lda lp+1
        ora #$04                ; the same lot in the write half
        sta lp+1
        lda lb
        sta $3E
        txa
        ldy #0
        sta (lp),y
        lda lp+1
        and #$FB
        sta lp+1
        lda curslice
        sta $3F
        rts

; LotSkip: Y = how many lots of bare land or road there are from lp in RAM
; bank lb, X at most. The roads among them are counted into CROAD.
        SUBROUTINE
LotSkip stx tbuf
        lda lb
        sta $3E
        ldy #0
.lot    lda (lp),y
        cmp #K_ROAD
        bcc .on
        bne .done
        inc CROAD
        bne .on
        inc CROAD+1
.on     iny
        cpy tbuf
        bne .lot
.done   lda curslice
        sta $3F
        rts

; LotFill: the 8 bytes in tbuf, 2 bits a lot and the first lot in a byte's
; top bits, to the 32 lots from lp in RAM bank lb. The world starts so.
        SUBROUTINE
LotFill lda lp+1
        ora #$04
        sta lp+1
        lda lb
        sta $3E
        ldx #0
        ldy #0
.byte   lda tbuf,x
        sta wp
.lot    lda #0
        asl wp
        rol
        asl wp
        rol
        sta (lp),y
        iny
        tya
        and #3
        bne .lot
        inx
        cpx #8
        bne .byte
        lda lp+1
        and #$FB
        sta lp+1
        lda curslice
        sta $3F
        rts

; MapByte: 8 dots of the survey map, a dot a lot: the 8 lots from lp in RAM
; bank lb, which are in row WY of the world, to row WY of the picture's
; column strip at wp. MapDot says what each kind of lot shows: $80 lit, $40
; every other dot, 0 dark.
        SUBROUTINE
MapByte lda lb
        sta $3E
        ldy #0
.lot    lda (lp),y
        and #$0F
        tax
        lda MapDotF,x
        asl                     ; carry: lit
        bpl .set
        tya                     ; every other dot: the lot's column and row, one odd
        eor WY
        lsr
.set    rol tbuf
        iny
        cpy #8
        bne .lot
        lda #RAM_PIC
        sta $3E
        lda #79                 ; the kernel counts down
        sec
        sbc WY
        tay
        lda tbuf
        sta (wp),y
        lda curslice
        sta $3F
        rts
MapDotF .byte 0, 0, $40, $80, $80, $80, $80, $80, $80, $80, $80, $80, 0, 0, 0, 0

; MapXor: turn over the dots of mask A in the 8 rows of block row BY, in
; column strip X of the picture. Twice puts them back.
        SUBROUTINE
MapXor  sta tbuf
        lda ColWLo,x
        sta wp
        sta lp
        lda ColWHi,x
        sta wp+1
        sec
        sbc #>WOFF              ; the same bytes where they are read
        sta lp+1
        lda #RAM_PIC
        sta $3E
        lda BY
        asl
        asl
        asl
        eor #$FF
        sec
        adc #79                 ; 79 - the block's top row
        tay
        ldx #8
.row    lda (lp),y
        eor tbuf
        sta (wp),y
        dey
        dex
        bne .row
        lda curslice
        sta $3F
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

; TextCall: half a line of text. The text and its words have a slice of their own.
TextCall
        lda #SL_TEXT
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

; SimGet: A = the lot at WX, WY, with lp on it. Off the world is 0.
        SUBROUTINE
SimGet  ldx WX
        cpx #WORLD_W
        bcs .off
        ldy WY
        cpy #WORLD_H
        bcs .off
        tya                     ; the row of blocks is the RAM bank
        lsr
        lsr
        lsr
        clc
        adc #RAM_WORLD
        sta lb
        tya
        and #7
        tay
        txa
        clc
        adc SimRowLo,y
        sta lp
        lda SimRowHi,y
        adc #0
        sta lp+1
        jmp LotRd
.off    lda #0
        rts

SimRowLo
N       SET 0
        REPEAT 8
        .byte <($F000 + N * WORLD_W)
N       SET N + 1
        REPEND
SimRowHi
N       SET 0
        REPEAT 8
        .byte >($F000 + N * WORLD_W)
N       SET N + 1
        REPEND

; The blocks each service serves, kept with the town's numbers: for each
; service a byte for each row of blocks, a bit for each block across.
; CoverSet: note the blocks of mask A in row of blocks X, for next month.
; CoverTurn: what was noted in row X becomes what counts, and the notes
; start again.
        SUBROUTINE
CoverSet
        ldy #RAM_WORLD
        sty $3E
        ora STATS+S_NEXT,x
        sta STATS+$400+S_NEXT,x
        ldy curslice
        sty $3F
        rts
CoverTurn
        ldy #RAM_WORLD
        sty $3E
        ldy #4                  ; the four services
.turn   lda STATS+S_NEXT,x
        sta STATS+$400+S_COVER,x
        lda #0
        sta STATS+$400+S_NEXT,x
        txa
        clc
        adc #8
        tax
        dey
        bne .turn
        ldy curslice
        sty $3F
        rts

; CoverRd3: the blocks served in row of blocks X, to tbuf: the parks', the
; fire houses', the schools'.
CoverRd3
        ldy #RAM_WORLD
        sty $3E
        lda STATS+S_COVER,x
        sta tbuf
        lda STATS+S_COVER+8,x
        sta tbuf+1
        lda STATS+S_COVER+16,x
        sta tbuf+2
        lda STATS+S_COVER+24,x
        sta tbuf+3
        ldy curslice
        sty $3F
        rts

; StatInc: kept number X is one more, to 255 and no further.
        SUBROUTINE
StatInc ldy #RAM_WORLD
        sty $3E
        lda STATS,x
        clc
        adc #1
        bcs .full
        sta STATS+$400,x
.full   ldy curslice
        sty $3F
        rts

; StatZero: kept numbers X to Y-1 are 0.
        SUBROUTINE
StatZero
        sty t0
        ldy #RAM_WORLD
        sty $3E
        lda #0
.zero   sta STATS+$400,x
        inx
        cpx t0
        bne .zero
        ldy curslice
        sty $3F
        rts

; ServedAdd: A, a house's size, is added to the people each service serves,
; for the services that serve its block: tbuf has them (CoverRd3) and DIG
; the block's bit.
        SUBROUTINE
ServedAdd
        sta t0
        ldy #RAM_WORLD
        sty $3E
        ldx #3
        ldy #6
.s      lda tbuf,x
        and DIG
        beq .n
        clc
        lda STATS+S_SRV,y
        adc t0
        sta STATS+$400+S_SRV,y
        bcc .n
        lda STATS+S_SRV+1,y
        adc #0
        sta STATS+$400+S_SRV+1,y
.n      dey
        dey
        dex
        bpl .s
        ldy curslice
        sty $3F
        rts

; Sim2Call: the rules call their once-a-month sums, in another slice.
Sim2Call
        lda #SL_SIM2
        sta curslice
        sta $3F
        jsr Sim2
        lda #SL_SIM
        sta curslice
        sta $3F
        rts
