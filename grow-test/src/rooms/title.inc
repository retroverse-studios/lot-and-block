; Title: the game's name in big letters over a street of its own buildings,
; and five choices under it.
;
;   > LEVEL     NORMAL $2000        easy, normal or hard: the money to start with.
;                                   Easy also starts with a small town laid out
;     YEARS     25 GOAL  200        10, 25, 50 or 99 years, and the people to have by then
;     FOCUS     MONEY               what the final grade, given in that year, is for:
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
        lda #TITLE_N-1
        sta TSEL
.kept   ldx TSEL
        lda TitleStat,x
        tax
        jsr StatRd
        ldx TSEL
        sta TV,x
        cmp TitleMost,x
        bcs .fresh
        dec TSEL
        bpl .kept
        ldx #S_LNUM
        jsr StatRd
        sta TNUM
        jmp .set
.fresh  ldx #TITLE_N-1          ; switched on: normal, 25 years, money, the first land and the solid picture
.new    lda TitleNew,x
        sta TV,x
        dex
        bpl .new
        inx
        stx TNUM
.set    lda TPIC
        sta flicker
        lda #0
        sta TSEL
        lda #[1<<TITLE_N]-1
        sta TTD
        sta TNM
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
        ldx #TITLE_N-1          ; fire: keep the choices, and lay the world out
.keep   stx TSEL
        ldy TV,x
        lda TitleStat,x
        tax
        tya
        jsr StatWr
        ldx TSEL
        dex
        bpl .keep
        lda TLAND               ; a RANDOM land's number is how long the title was up
        cmp #L_RANDOM
        bne .numbd
        lda TRND
        sta TNUM
.numbd  ldx #S_LNUM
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
        cmp #TITLE_LAND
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
        cmp #TITLE_N-1
        bcs .side
        inc TSEL
        bne .marks
.up     lda joyNew
        and #$10                ; up: the one before
        beq .side
        lda TSEL
        beq .side
        dec TSEL
.marks  lda #[1<<TITLE_N]-1     ; the lines' names again, with the mark
        sta TNM
.side   lda joyNew
        and #$C0
        beq .units
        ldx TSEL
        cpx #TITLE_LAND
        beq .land
        bcc .walk
        lda TPIC                ; the picture: either way is the other one
        eor #1
        sta flicker
        bpl .put
.walk   bit joyNew              ; the level, the years and the focus: right is the next, left the one before
        bpl .less
        lda TV,x
        clc
        adc #1
        cmp TitleMost,x
        bcs .units
        bcc .put
.less   lda TV,x
        beq .units
        sbc #0                  ; 1 less: carry is clear, from the cpx
.put    sta TV,x
        jmp .ask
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
.ldraw  ldx #TITLE_LAND
.ask    lda TitleBit,x
        ora TTD
        sta TTD
.lnone
.units
.text   lda TTD                 ; the text, a piece a unit
        ora TNM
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

; TitleKernel: rows 0 to 45 from ROM, two dark lines for row 46, and the kit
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
        ldy #78-TITLE_LINES
        jmp HiGo

; TitleText: draw the first piece asked for: the lines' names, in TNM, with
; the mark on the stick's line, and then the choices, in TTD.
        SUBROUTINE
TitleText
        ldy #0                  ; its column
        lda TNM
        bne .which
        ldy #12
        lda TTD
.which  sty tcol
        ldx #0
.find   lsr
        bcs .got
        inx
        bne .find
.got    lda TitleRow,x
        sta trow
        lda #12
        sta tlen
        lda TitleBit,x
        eor #$FF
        cpy #0
        bne .value
        and TNM
        sta TNM
        txa                     ; a name: line x 2, and 1 with the mark
        asl
        cpx TSEL
        bne .plain
        ora #1
.plain  tay
        lda #>TitleNames
        sta tptr+1
        lda #<TitleNames
        bne .add
.value  and TTD
        sta TTD
        ldy TV,x
        cpx #TITLE_LAND
        bne .words
        cpy #NLANDS
        bcs .number
.words  lda TitleHi,x
        sta tptr+1
        lda TitleLo,x
.add    clc                     ; and 12 x Y
        adc TitleMul12,y
        sta tptr
        bcc .draw
        inc tptr+1
.draw   jmp DrawStr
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

TITLE_N         = 5             ; the lines, and the land's among them
TITLE_LAND      = 3
TitleStat   .byte S_LEVEL, S_TERM, S_FOCUS, S_LPICK, S_PICT     ; where each choice is kept,
TitleMost   .byte 3, 4, 4, NLANDS+1, 2                          ; how many it has,
TitleNew    .byte LEVEL_NORMAL, TERM_25, 0, 0, 1                ; the first one,
TitleLo     .byte <LevelNames, <TermNames, <FocusNames, <LandNames, <TitlePict      ; and its words
TitleHi     .byte >LevelNames, >TermNames, >FocusNames, >LandNames, >TitlePict
TitleBit    .byte 1, 2, 4, 8, 16
TitleRow    .byte 47, 53, 59, 65, 72        ; the kit stops for a dark line over rows 64 and 72
TitleMul12  .byte 0, 12, 24, 36, 48, 60, 72, 84, 96, 108
TitleNames  .byte "  LEVEL     ", "> LEVEL     "
            .byte "  YEARS     ", "> YEARS     "
            .byte "  FOCUS     ", "> FOCUS     "
            .byte "  LAND      ", "> LAND      "
            .byte "  PICTURE   ", "> PICTURE   "
TitlePict   .byte "SCANLINES   ", "SOLID       "
