; Title: the game's name in big letters over a street of its own buildings,
; and four choices under it.
;
;   > LEVEL     NORMAL $2000        easy, normal or hard: the money to start with.
;                                   Easy also starts with a small town laid out
;     FOCUS     MONEY               what the final grade, in year 25, is for:
;                                   money, learning, leisure or all round
;     LAND      RIVER BEND          one of five lands, or RANDOM: a new one each game, or NO. 000 to NO. 255:
;                                   right of RANDOM, any land by its number. The last RANDOM land's is there first
;     PICTURE   SOLID
;
; Up and down choose the line, left and right change it, fire starts. The
; choices are kept in the cartridge's RAM, so RESET in the game comes back
; here with them as they were. The picture is solid, which flickers, or
; scanlines, which do not: the kit draws both.
;
; The name and the street are drawn from ROM by a kernel of the room's own,
; TitleKernel, so that each row can have its own colour: a sunset. The kit
; draws the choices.

T_TEXT_TICKS    = TEXT_TICKS+10        ; the number's line is put together first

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
        ldx #S_LNUM
        jsr StatRd
        sta TNUM
        inx                     ; S_LPICK
        jsr StatRd
        sta TLAND
        cmp #NLANDS+1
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
        sta TNUM
        lda #1
        sta TPIC
.set    lda TPIC
        sta flicker
        lda #0
        sta TSEL
        lda #$FF
        sta TTD
        lda #>TitleSun
        sta TSUN+1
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
.lamp   ldx #<TitleSun          ; the TV type switch: the sunset, or greens
        lda SWCHB
        and #$08
        bne .col
        ldx #<TitleGrn
.col    stx TSUN
        ACTION_COLOUR           ; the choices are all for the stick
        txa
        jsr TextCols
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
        lda TLAND               ; a RANDOM land's number is how long the title was up
        cmp #L_RANDOM
        bne .numbd
        lda TRND
        sta TNUM
.numbd  ldx #S_LPICK
        lda TLAND
        jsr StatWr
        dex                     ; S_LNUM
        lda TNUM
        jsr StatWr
        ldx #S_LAND             ; to the room that draws it, a numbered land is a RANDOM one
        lda TLAND
        cmp #NLANDS
        bcc .lkind
        lda #L_RANDOM
.lkind  jsr StatWr
        inx                     ; S_RSEED: the number, and the number turned over
        lda TNUM
        jsr StatWr
        inx
        lda TNUM
        eor #$FF
        jsr StatWr
        ldx #S_CHANCE           ; when fire was pressed, for the town's code (pack.inc)
        lda TRND
        eor TRND+1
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
.stick  lda TSEL                ; on a land's number, a stick held runs through the numbers
        cmp #2
        bne .norpt
        lda TLAND
        cmp #NLANDS
        bne .norpt
        lda joy
        and #$C0
        bne .held
        sta TRPT
        beq .norpt
.held   inc TRPT
        lda TRPT
        cmp #26
        bcc .norpt
        lda #24                 ; after 24 frames, a step every other frame
        sta TRPT
        lda joy
        and #$C0
        ora joyNew
        sta joyNew
.norpt  lda joyNew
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
.land   bit joyNew              ; the land: RANDOM is the last, and right of it are the numbers
        bpl .lleft
        lda TLAND
        cmp #NLANDS
        bcc .linc
        lda TNUM
        cmp #255
        beq .lnone
        inc TNUM
        bne .ldraw              ; always: it is not 0
.linc   inc TLAND
        bne .ldraw
.lleft  lda TLAND
        beq .lnone
        cmp #NLANDS
        bcc .ldec
        lda TNUM
        beq .ldec               ; left of number 0 is RANDOM
        dec TNUM
        jmp .ldraw
.ldec   dec TLAND
.ldraw  lda #$20
        bne .ask
.lnone  jmp .units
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
.units
.text   lda TTD                 ; the text, a piece a unit
        beq .out
        TIME_LEFT T_TEXT_TICKS
        bcc .out
        jsr TitleText
        jmp .text
.out    rts

; TLINE: one line of the title's picture, as the kit's HLINE has it, with the
; row's colour first, before the beam reaches the picture. {1}-{6}: the six
; columns. {7}: 1 when the sprites sit 8 dots further right.
        MAC TLINE
        lda (TSUN),y            ; 5
        sta COLUP0              ; 8
        sta COLUP1              ; 11
        lda {1},y               ; 15
        sta GRP0                ; 18
        lda {2},y               ; 22
        sta GRP1                ; 25
        ldx {5},y               ; 29
        nop
        nop                     ; 33
        IF {7}
        bit frame               ; 36
        ENDIF
        lda {3},y               ; 37 / 40
        sta GRP0                ; 40 / 43
        lda {4},y               ; 44 / 47
        sta GRP1                ; 47 / 50
        stx GRP0                ; 50 / 53
        lda {6},y               ; 54 / 57
        sta GRP1                ; 57 / 60
        ENDM

; TitleKernel: rows 0 to 46 from ROM, two dark lines for row 47, and the kit
; draws the rest. Scanlines or solid, as the kit's own picture is.
        SUBROUTINE
TitleKernel
        ldy #TITLE_LINES-1
        lda flicker
        bne .solid
        sta WSYNC
.s      TLINE TC0,TC2,TC4,TC6,TC8,TC10,0
        lda #$80                ; 59: right 8 at the next line's start
        sta HMP0                ; 62
        sta HMP1                ; 65
        sta WSYNC
        sta HMOVE               ; 3
        TLINE TC1,TC3,TC5,TC7,TC9,TC11,0        ; 60
        sta HMCLR               ; 63
        nop                     ; 65
        bit frame               ; 68
        dey                     ; 70
        sta HMOVE               ; 73: late, so 0 is 8 dots left
        bpl .s                  ; 76, the next line's 0
        IF (>.s) != (>*)
            ECHO "the title's scanline loop crosses a page"
            ERR
        ENDIF
        jmp .last
.solid  lda frame
        lsr
        bcc .a
        jmp .b
.a      sta WSYNC
        TLINE TC0,TC2,TC4,TC6,TC8,TC10,0
        sta WSYNC
        TLINE TC0,TC2,TC4,TC6,TC8,TC10,0
        dey
        bpl .a
        bmi .end
.b      sta WSYNC
        TLINE TC1,TC3,TC5,TC7,TC9,TC11,1
        sta WSYNC
        TLINE TC1,TC3,TC5,TC7,TC9,TC11,1
        dey
        bpl .b
.end    sta WSYNC
.last   lda #0
        sta GRP0
        sta GRP1
        ACTION_COLOUR           ; the choices
        stx COLUP0
        stx COLUP1
        sta WSYNC
        ldy #79-48
        jmp HiGo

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
        cpy #NLANDS
        bcs .number
        lda #<LandNames
        ldx #>LandNames
        bne .twelve
.number ldx #11                 ; NO. and the number, put together in TSTR
        lda #" "
.space  sta TSTR,x
        dex
        bpl .space
        lda #"N"
        sta TSTR
        lda #"O"
        sta TSTR+1
        lda #"."
        sta TSTR+2
        lda TNUM
        ldx #"0"
.hund   cmp #100
        bcc .tens
        sbc #100
        inx
        bne .hund
.tens   stx TSTR+4
        ldx #"0"
.ten    cmp #10
        bcc .ones
        sbc #10
        inx
        bne .ten
.ones   stx TSTR+5
        ora #"0"
        sta TSTR+6
        lda #TSTR
        sta tptr
        lda #0
        sta tptr+1
        jmp DrawStr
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
