; Title: the game's name in big letters over a street of its own buildings,
; and two choices under it.
;
;   > LEVEL     NORMAL $2000        easy, normal or hard: the money to start with.
;     PICTURE   SOLID               Easy also starts with a small town laid out
;        FIRE TO START
;
; Up and down choose the line, left and right change it, fire starts. The
; choices are kept in the cartridge's RAM, so RESET in the game comes back
; here with them as they were. The picture is solid, which flickers, or
; scanlines, which do not: the kit draws both.

T_TILE_TICKS    = 8             ; a tile of the picture: 5.8 ticks at most, measured by run_rom.py, and 2 to spare
T_TEXT_TICKS    = TEXT_TICKS+4

        SUBROUTINE
TitleInit
        ldx #S_MAGIC            ; the choices kept from the last game, if this RAM
        jsr StatRd              ; has ever held any: at switching on it holds anything
        cmp #KEPT
        bne .fresh
        inx
        jsr StatRd
        cmp #KEPT2
        bne .fresh
        ldx #S_LEVEL
        jsr StatRd
        sta TLEVEL
        cmp #3
        bcs .fresh
        ldx #S_PICT
        jsr StatRd
        sta TPIC
        cmp #2
        bcc .set
.fresh  lda #LEVEL_NORMAL       ; switched on: normal, and the solid picture
        sta TLEVEL
        lda #1
        sta TPIC
.set    lda TPIC
        sta flicker
        lda #0
        sta TSEL
        sta TX
        sta TY
        lda #$FF
        sta TTD
        lda #<TitlePic
        sta TSRC
        lda #>TitlePic
        sta TSRC+1
        rts

; Called twice a frame. A = 0 the first time: read the controls then.
        SUBROUTINE
TitleWork
        cmp #0
        bne .units
        ldx #LAMP               ; the TV type switch: yellow, or green
        lda SWCHB
        and #$08
        bne .col
        ldx #GREEN
.col    stx COLUP0
        stx COLUP1
        lda btnNew
        bpl .stick
        ldx #S_LEVEL            ; fire: keep the choices, and lay the world out
        lda TLEVEL
        jsr StatWr
        ldx #S_PICT
        lda TPIC
        jsr StatWr
        ldx #S_MAGIC
        lda #KEPT
        jsr StatWr
        inx
        lda #KEPT2
        jsr StatWr
        lda #ROOM_SEED
        sta nextroom
        rts
.stick  lda joyNew
        and #$30                ; up or down: the other line
        beq .side
        lda TSEL
        eor #1
        sta TSEL
        lda TTD
        ora #$C0
        sta TTD
.side   lda joyNew
        and #$C0
        beq .units
        lda TSEL
        bne .pict
        bit joyNew              ; the level: right is harder, left easier
        bpl .left
        lda TLEVEL
        cmp #2
        bcs .units
        inc TLEVEL
        bne .level
.left   lda TLEVEL
        beq .units
        dec TLEVEL
.level  lda TTD
        ora #$02
        sta TTD
        bne .units
.pict   lda TPIC                ; the picture: either way is the other one
        eor #1
        sta TPIC
        sta flicker
        lda TTD
        ora #$08
        sta TTD
.units  lda TY                  ; the picture first, a tile a unit
        cmp #TITLE_TILE_ROWS
        bcs .text
        TIME_LEFT T_TILE_TICKS
        bcc .out
        jsr TitleTile
        jmp .units
.text   lda TTD                 ; then the text, a piece a unit
        beq .out
        TIME_LEFT T_TEXT_TICKS
        bcc .out
        jsr TitleText
        jmp .text
.out    rts

        SUBROUTINE
TitleTile
        ldy #7
.copy   lda (TSRC),y
        sta tbuf,y
        dey
        bpl .copy
        clc
        lda TSRC
        adc #8
        sta TSRC
        bcc .put
        inc TSRC+1
.put    ldx TX
        ldy TY
        jsr PutTile
        inc TX
        lda TX
        cmp #12
        bcc .out
        lda #0
        sta TX
        inc TY
.out    rts

; TitleText: draw the lowest piece asked for in TTD. Pieces 0, 2, 4 and 5
; are the lines as written below; 1 is the level, 3 the picture, and 6 and
; 7 the mark beside the line the stick is on.
        SUBROUTINE
TitleText
        ldx #0
        lda TTD
.find   lsr
        bcs .got
        inx
        bne .find
.got    lda TitleBit,x
        eor #$FF
        and TTD
        sta TTD
        lda TitleRow,x
        sta trow
        lda TitleCol,x
        sta tcol
        lda TitleLen,x
        sta tlen
        ldy #0
        cpx #1
        bne .n1
        ldy TLEVEL              ; the level's name and money
        lda #<LevelNames
        ldx #>LevelNames
        bne .twelve
.n1     cpx #3
        bne .n3
        ldy TPIC
        lda #<TitlePict
        ldx #>TitlePict
        bne .twelve
.n3     cpx #6
        bcc .line
        txa                     ; the mark, on the stick's line only
        and #1
        cmp TSEL
        bne .blank
        iny
.blank  lda #<TitleMark
        ldx #>TitleMark
        bne .twelve
.line   lda TitleLo,x
        sta tptr
        lda TitleHi,x
        sta tptr+1
        jmp DrawStr
.twelve stx tptr+1              ; A and X + 12 x Y
        clc
        adc TitleMul12,y
        sta tptr
        bcc .draw
        inc tptr+1
.draw   jmp DrawStr

TitleBit    .byte 1, 2, 4, 8, 16, 32, 64, 128
TitleRow    .byte 56, 56, 64, 64, 72, 72, 56, 64
TitleCol    .byte 0, 12, 0, 12, 0, 12, 0, 0
TitleLen    .byte 12, 12, 12, 12, 12, 12, 2, 2
TitleLo     .byte <TitleL0, 0, <TitleL1, 0, <TitleL2, <TitleL3
TitleHi     .byte >TitleL0, 0, >TitleL1, 0, >TitleL2, >TitleL3
TitleMul12  .byte 0, 12, 24
TitleL0     .byte "  LEVEL     "
TitleL1     .byte "  PICTURE   "
TitleL2     .byte "     FIRE TO"
TitleL3     .byte " START      "
TitlePict   .byte "SCANLINES   ", "SOLID       "
TitleMark   .byte "            ", "> "
