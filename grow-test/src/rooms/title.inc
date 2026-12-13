; Title: the game's name in big letters over a street of its own buildings,
; and four choices under it.
;
;   > LEVEL     NORMAL $2000        easy, normal or hard: the money to start with.
;                                   Easy also starts with a small town laid out
;     FOCUS     MONEY               what the final grade, in year 25, is for:
;                                   money, learning, leisure or all round
;     LAND      RIVER BEND          one of five lands, or RANDOM: a new one each game
;     PICTURE   SOLID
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
        ldx #S_FOCUS
        jsr StatRd
        sta TFOC
        cmp #4
        bcs .fresh
        ldx #S_LAND
        jsr StatRd
        sta TLAND
        cmp #NLANDS
        bcs .fresh
        ldx #S_PICT
        jsr StatRd
        sta TPIC
        cmp #2
        bcc .set
.fresh  lda #LEVEL_NORMAL       ; switched on: normal, money, and the solid picture
        sta TLEVEL
        lda #0
        sta TFOC
        sta TLAND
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
        beq .first
        jmp .units
.first  inc TRND                ; how long the title has been up
        bne .lamp
        inc TRND+1
.lamp   ldx #LAMP               ; the TV type switch: yellow, or green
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
        ldx #S_FOCUS
        lda TFOC
        jsr StatWr
        ldx #S_LAND
        lda TLAND
        jsr StatWr
        inx                     ; S_RSEED
        lda TRND
        jsr StatWr
        inx
        lda TRND+1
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
        and #$20                ; down: the next line
        beq .up
        lda TSEL
        cmp #3
        bcs .side
        inc TSEL
        bne .marks
.up     lda joyNew
        and #$10                ; up: the one before
        beq .side
        lda TSEL
        beq .side
        dec TSEL
.marks  lda TTD                 ; the four lines' names again, with the mark
        ora #$55
        sta TTD
.side   lda joyNew
        and #$C0
        beq .units
        ldx TSEL
        beq .lvl
        dex
        beq .focus
        dex
        beq .land
        lda TPIC                ; the picture: either way is the other one
        eor #1
        sta TPIC
        sta flicker
        lda #$80
        bne .ask
.land   bit joyNew              ; the land: RANDOM is the last
        bpl .lleft
        lda TLAND
        cmp #NLANDS-1
        bcs .units
        inc TLAND
        bne .ldraw
.lleft  lda TLAND
        beq .units
        dec TLAND
.ldraw  lda #$20
        bne .ask
.focus  bit joyNew              ; the focus: four of them
        bpl .fleft
        lda TFOC
        cmp #3
        bcs .units
        inc TFOC
        bne .fdraw
.fleft  lda TFOC
        beq .units
        dec TFOC
.fdraw  lda #$08
        bne .ask
.lvl    bit joyNew              ; the level: right is harder, left easier
        bpl .left
        lda TLEVEL
        cmp #2
        bcs .units
        inc TLEVEL
        bne .level
.left   lda TLEVEL
        beq .units
        dec TLEVEL
.level  lda #$02
.ask    ora TTD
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

; TitleText: draw the lowest piece asked for in TTD. Pieces 0, 2, 4 and 6
; are the four lines' names, with the mark on the stick's line; 1 is the
; level, 3 the focus, 5 the land and 7 the picture.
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
        lda #12
        sta tlen
        txa
        lsr                     ; the line, and carry: the right half
        tay
        lda #0
        bcc .col
        lda #12
.col    sta tcol
        lda TitleRow,y
        sta trow
        txa
        lsr
        bcs .value
        tya                     ; a name: line x 2, and 1 with the mark
        asl
        cpy TSEL
        bne .plain
        ora #1
.plain  tay
        lda #<TitleNames
        ldx #>TitleNames
        bne .twelve
.value  cpy #1
        bcc .level
        beq .focus
        cpy #2
        beq .land
        ldy TPIC
        lda #<TitlePict
        ldx #>TitlePict
        bne .twelve
.land   ldy TLAND
        lda #<LandNames
        ldx #>LandNames
        bne .twelve
.focus  ldy TFOC
        lda #<FocusNames
        ldx #>FocusNames
        bne .twelve
.level  ldy TLEVEL              ; the level's name and money
        lda #<LevelNames
        ldx #>LevelNames
.twelve stx tptr+1              ; A and X + 12 x Y
        clc
        adc TitleMul12,y
        sta tptr
        bcc .draw
        inc tptr+1
.draw   jmp DrawStr

TitleBit    .byte 1, 2, 4, 8, 16, 32, 64, 128
TitleRow    .byte 48, 56, 64, 72
TitleMul12  .byte 0, 12, 24, 36, 48, 60, 72, 84
TitleNames  .byte "  LEVEL     ", "> LEVEL     "
            .byte "  FOCUS     ", "> FOCUS     "
            .byte "  LAND      ", "> LAND      "
            .byte "  PICTURE   ", "> PICTURE   "
TitlePict   .byte "SCANLINES   ", "SOLID       "
