; The town itself as codes for a phone, for code.inc: every road and building,
; packed. tools/city.py says how and packs the same bytes, and the report
; page's city.js unpacks them.
;
; The town is a string of yes or no questions. Each has a chance of a yes, a
; byte in the RAM, which moves an eighth of the way to every answer. The
; coder keeps a low end and a range, a byte each: a yes takes the split's
; share of the range and a no the rest, and what is sure comes out as bits. A
; carry goes back through the bits already out.
;
; One question a unit, so a unit is short. CTSTEP is which comes next. The
; packed bytes go after the lots of the world's last five rows of blocks, and
; stay there while the page is up. It begins while the report is on show, so
; it is often done before it is asked for. Then a code at a time is copied to where
; the report was, and pack.inc makes the message of it.

        SUBROUTINE
CityWork
        ldx QST
        cpx #QS_CITY
        beq .city
        cpx #QS_PART
        beq .part
        cpx #QS_WORDS
        bne .out                ; the rest is the other slices'
        TIME_LEFT CT_WORD_TICKS
        bcc .out
        jsr CtWords
        jmp CityWork
.part   TIME_LEFT CT_PART_TICKS
        bcc .out
        jsr CtPart
        jmp CityWork
.city   lda INTIM
        bmi .out
        ldx QK
        beq .most
        ldx CTSTEP
.most   cmp CtNeed,x            ; (before CtStart is done, a row's ticks: its own are 1 more)
        bcc .out
        jsr .unit
        jmp CityWork
.out    rts
.unit   ldx CTSTEP
        lda QK
        bne .go
        jmp CtStart
CtNeed  .byte 23, 20, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 20       ; timer ticks: a row 17.2 at most, a lot 16.0, a question 12.1, measured
.go     lda CtHi,x
        pha
        lda CtLo,x
        pha
        rts

ST_SCAN = 0                     ; has the block anything on it? A row of its lots a unit
ST_LOT  = 1                     ; is the lot built on?
ST_ROAD = 2
ST_ZONE = 3                     ; a house, shop or works?
ST_HOUSE = 4
ST_SHOP = 5
ST_BIG  = 6                     ; size 2 or 3?
ST_ODD  = 7                     ; size 1 or 3?
ST_POWER = 8
ST_LEVEE = 9
ST_PAIR = 10                    ; a school or health, not a park or safety?
ST_WHICH = 11
ST_RANK = 12
ST_TOP  = 13
ST_END  = 14
CtLo    .byte <(CtScan-1), <(CtLot-1), <(CtRoad-1), <(CtZone-1), <(CtHouse-1), <(CtShop-1), <(CtBig-1), <(CtOdd-1)
        .byte <(CtPower-1), <(CtLevee-1), <(CtPair-1), <(CtWhich-1), <(CtRank-1), <(CtTop-1), <(CtEnd-1)
CtHi    .byte >(CtScan-1), >(CtLot-1), >(CtRoad-1), >(CtZone-1), >(CtHouse-1), >(CtShop-1), >(CtBig-1), >(CtOdd-1)
        .byte >(CtPower-1), >(CtLevee-1), >(CtPair-1), >(CtWhich-1), >(CtRank-1), >(CtTop-1), >(CtEnd-1)

; CtStart: the chances to the RAM, 12 a unit, and the coder's start. QK = 0
; until it is done.
        SUBROUTINE
CtStart lda #12
        sta QT
.b      ldx QI
        cpx #CT_NQ
        bcs .go
        jsr CtChAt
        lda CtChance,x
        jsr LotWr
        inc QI
        dec QT
        bne .b
        rts
.go     ldx #19                 ; CTSTEP to CTM
        lda #0
.z      sta QEC,x
        dex
        bpl .z
        lda #255
        sta CTRNG
        lda #1
        sta CTACC
        sta QK
        rts

; CtChAt: lp and lb on the chance of question X.
CtChAt  txa
        clc
        adc #CT_CHANCES
        sta lp
        lda #>STATS
        sta lp+1
        lda #RAM_REP
        sta lb
        rts

; ---------------------------------------------------------------- the coder
; CtAsk: the answer CTYES, 0 or 1, to question CTQ. CtA and CtAX come with A
; for the answer and X for the question.
        SUBROUTINE
CtAX    stx CTQ
CtA     sta CTYES
CtAsk   ldx CTQ
        jsr CtChAt
        jsr LotRd
        sta CTCH
        ldx CTRNG               ; the split, less 1: (range - 1) x chance / 256
        dex
        stx CTM
        lda #0
        ldx #8
.m      lsr CTM
        bcc .n
        clc
        adc CTCH
.n      ror
        dex
        bne .m
        sta CTM
        lda CTYES
        beq .no
        lda CTCH                ; yes: the chance goes up by (256 - it) / 8
        eor #$FF
        clc
        adc #1
        lsr
        lsr
        lsr
        clc
        adc CTCH
        jsr LotWr
        ldx CTM
        inx
        stx CTRNG
        jmp .norm
.no     lda CTCH                ; no: down by it / 8
        lsr
        lsr
        lsr
        sta QT
        lda CTCH
        sec
        sbc QT
        jsr LotWr
        lda CTRNG
        clc
        sbc CTM                 ; range - split
        sta CTRNG
        lda CTLOW
        sec
        adc CTM                 ; low + split
        sta CTLOW
        bcc .norm
        jsr CtCarry
.norm   lda CTRNG
        bmi .out
        asl CTRNG
        asl CTLOW
        rol CTACC
        bcc .norm
        jsr CtByte
        jmp .norm
.out    rts

; CtByte: eight bits are out: to the RAM. More than the RAM holds is let go,
; and CtEnd sees that there were too many.
        SUBROUTINE
CtByte  lda CTNHI
        cmp #5
        bcs .full
        tax
        lda CTNLO
        jsr CtAt
        lda CTACC
        jsr LotWr
        inc CTNLO
        bne .full
        inc CTNHI
.full   lda #1                  ; the 1 that says when the next eight are there
        sta CTACC
        rts

; CtAt: lp and lb on packed byte A + 256 x X.
CtAt    sta lp
        txa
        clc
        adc #RAM_CITY
        sta lb
        lda #>STATS
        sta lp+1
        rts

; CtCarry: 1 more to the bits that are out: CTACC's, and if those were all 1
; to the byte before, and so on.
        SUBROUTINE
CtCarry ldx CTACC
        inx
        txa
        and CTACC
        beq .all
        stx CTACC
        rts
.all    txa                     ; all 1: they turn 0, under the same mark
        bne .half
        sec                     ; (there were seven)
        bcs .r
.half   clc
.r      ror
        sta CTACC
        lda CTNLO
        sta QT
        lda CTNHI
        sta QT2
.back   lda QT
        bne .lo
        dec QT2
.lo     dec QT
        ldx QT2
        lda QT
        jsr CtAt
        jsr LotRd
        clc
        adc #1
        jsr LotWr               ; (X is what was written)
        txa
        beq .back
        rts

; ---------------------------------------------------------------- the questions
; CtScan: a row of the block's lots. The first with something on it answers
; yes, and the last row without it no. LotSkip counts roads as well: that
; count is the rules', so it is put back.
        SUBROUTINE
CtScan  jsr CtHere
        cmp #K_ROAD
        bcs .full
        lda CROAD
        sta QT
        lda CROAD+1
        sta QT2
        ldx #12
        jsr LotSkip
        lda CROAD
        eor QT
        tax
        lda QT
        sta CROAD
        lda QT2
        sta CROAD+1
        txa
        bne .full
        cpy #12
        bcc .full
        inc CTY
        lda CTY
        and #7
        bne .out
        lda CTY
        sec
        sbc #8
        sta CTY
        lda #0
        beq .say
.full   lda CTY
        and #$F8
        sta CTY
        lda #1
.say    sta CTYES
        ldx #40                 ; + 1 if the block to the left has something, + 1 if the one above has
        lda CTX
        beq .up
        lda CTFULL              ; the last eight blocks' answers
        lsr
        bcc .up
        inx
.up     bit CTFULL
        bpl .q
        inx
.q      stx CTQ
        lda CTYES
        lsr
        rol CTFULL
        lda CTYES
        beq .empty
        lda #0
        sta CTCOL
        lda #ST_LOT
        sta CTSTEP
        bne .ask
.empty  jsr CtNextB
.ask    jmp CtAsk
.out    rts

; CtHere: A = the kind of the lot at CTX, CTY, and CTLOT the lot.
CtHere  lda CTX
        sta WX
        lda CTY
        sta WY
        jsr SimGet
        sta CTLOT
        and #$0F
        rts

; CtNextB: on to the next block. CTX and CTY are its top left lot.
        SUBROUTINE
CtNextB lda CTX
        clc
        adc #12
        cmp #WORLD_W
        bcc .x
        lda CTY
        adc #7                  ; carry is set
        sta CTY
        lda #0
.x      sta CTX
        ldx #ST_SCAN
        lda CTY
        cmp #WORLD_H
        bcc .s
        ldx #ST_END
.s      stx CTSTEP
        rts

; CtNext: on to the next lot. A = what this one is to it (CtSides).
        SUBROUTINE
CtNext  sta CTLEFT
        lda #ST_LOT
        sta CTSTEP
        inc CTX
        inc CTCOL
        lda CTCOL
        cmp #12
        bcc .out
        lda CTX
        sbc #12                 ; carry is set
        sta CTX
        lda #0
        sta CTCOL
        inc CTY
        lda CTY
        and #7
        bne .out
        lda CTY
        sec
        sbc #8
        sta CTY
        jmp CtNextB
.out    rts

; CtSide: what lot A is to the ones beside it: 0 bare, 1 a road, 2 to 4 a
; house, shop or works, 5 anything else.
CtSide  and #$0F
        tax
        lda CtSides,x
        rts
CtSides .byte 0, 0, 0, 1, 2, 3, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5

        SUBROUTINE
CtLot   lda CTCOL
        bne .in
        ldx CTX                 ; a row's first: what is to its left
        dex
        stx WX
        lda CTY
        sta WY
        jsr SimGet
        jsr CtSide
        sta CTLEFT
.in     jsr CtHere
        sta CTK
        cmp #K_WATER            ; nothing is asked of water
        beq .bare
        dec WY
        jsr SimGet
        jsr CtSide
        sta CTUP
        lda CTLEFT
        asl
        sta QT
        asl
        adc QT
        adc CTUP
        sta CTQ
        lda CTK
        cmp #K_ROAD
        bcs .built
        lda #0
        sta CTYES
        jsr CtNext
        jmp CtAsk
.bare   lda #0
        jmp CtNext
.built  beq .kind               ; the check: a road, a power station and a levee by their
        cmp #K_POWER            ; kind alone, the rest without a flood or a view
        beq .kind
        cmp #K_LEVEE
        beq .kind
        lda CTLOT
        and #$3F
.kind   sta QT
        lda CTCHK
        asl
        adc #0
        eor QT
        sta CTCHK
        lda #1
        sta CTYES
        inc CTSTEP              ; ST_ROAD
        jmp CtAsk

        SUBROUTINE
CtRoad  ldx #36                 ; + 1 with a road to the left, + 2 with one above
        lda CTLEFT
        cmp #1
        bne .l
        inx
.l      lda CTUP
        cmp #1
        bne .u
        inx
        inx
.u      stx CTQ
        inc CTSTEP              ; ST_ZONE
        lda CTK
        cmp #K_ROAD
        beq CtLast1
CtNo    lda #0
        jmp CtA

; CtLast: the answer is yes, and it was the lot's last question. CtLastA: the answer is A.
CtLast1 lda #1
        sta CTYES
        bne .side
CtLast  lda #1
CtLastA sta CTYES
.side   lda CTK
        jsr CtSide
        jsr CtNext
        jmp CtAsk

        SUBROUTINE
CtZone  ldx #43
        stx CTQ
        lda CTK
        cmp #K_HOUSE
        bcc .no                 ; (it is not: a road has gone)
        cmp #K_WORKS+1
        bcs .no
        inc CTSTEP              ; ST_HOUSE
        lda #1
        jmp CtA
.no     lda #ST_POWER
        sta CTSTEP
        bne CtNo

        SUBROUTINE
CtHouse lda CTLEFT              ; a house, shop or works to the left, or if not above: 1 to 3
        jsr .near
        bne .n
        lda CTUP
        jsr .near
.n      sta CTNEAR
        clc
        adc #44
        tax
        lda CTK
        cmp #K_HOUSE
        beq .yes
        inc CTSTEP              ; ST_SHOP
        lda #0
        jmp CtAX
.yes    lda #ST_BIG
        sta CTSTEP
        lda #1
        jmp CtAX
.near   cmp #2
        bcc .none
        cmp #5
        bcs .none
        sbc #0                  ; 1 less: carry is clear
        rts
.none   lda #0
        rts

        SUBROUTINE
CtShop  lda CTNEAR
        clc
        adc #48
        tax
        inc CTSTEP              ; ST_BIG
        lda CTK
        and #1                  ; a shop is 5 and works 6
        jmp CtAX

        SUBROUTINE
CtBig   lda CTK
        clc
        adc #52-K_HOUSE
        tax
        inc CTSTEP              ; ST_ODD
        lda CTLOT
        and #$20
        beq .n
        lda #1
.n      jmp CtAX

        SUBROUTINE
CtOdd   lda CTK
        asl
        adc #55-2*K_HOUSE
        tax
        lda CTLOT
        and #$20
        beq .n
        inx
.n      stx CTQ
        lda CTLOT
        and #$10
        beq .z
        lda #1
.z      jmp CtLastA

        SUBROUTINE
CtPower ldx #61
        lda #K_POWER
        bne .is
CtLevee ldx #62
        lda #K_LEVEE
.is     stx CTQ
        inc CTSTEP
        cmp CTK
        bne .no
        jmp CtLast
.no     jmp CtNo

        SUBROUTINE
CtPair  ldx #63
        inc CTSTEP              ; ST_WHICH
        lda #0
        ldy CTK
        cpy #K_SCHOOL
        bcc .a
        lda #1
.a      jmp CtAX

        SUBROUTINE
CtWhich ldx #64
        inc CTSTEP              ; ST_RANK
        ldy CTK
        cpy #K_SCHOOL
        bcc .p
        inx
.p      lda #1
        cpy #K_FIRE
        beq .a
        cpy #K_HEALTH
        beq .a
        lda #0
.a      jmp CtAX

        SUBROUTINE
CtRank  lda #66
        sta CTQ
        inc CTSTEP              ; ST_TOP
        lda CTLOT
        and #$30
        bne .yes
        lda #0
        jmp CtLastA
.yes    lda #1
        jmp CtA

        SUBROUTINE
CtTop   lda #67
        sta CTQ
        lda CTLOT
        and #$20
        beq .a
        lda #1
.a      jmp CtLastA

; CtEnd: enough of the low end to say where in the range it is, to the end of
; a byte. Then how many codes that makes.
        SUBROUTINE
CtEnd   clc
        lda CTLOW
        adc #127
        sta CTLOW
        bcc .c
        jsr CtCarry
.c      asl CTLOW
.bit    rol CTACC
        bcs .byte
        lda CTACC
        cmp #1
        clc
        bne .bit
.byte   jsr CtByte
        ldx #0
.p      inx
        lda CTNHI
        bne .more
        lda CTNLO
        cmp #CT_PART+1
        bcc .last
.more   sec
        lda CTNLO
        sbc #CT_PART
        sta CTNLO
        bcs .p
        dec CTNHI
        jmp .p
.last   stx QT
        ldx #S_CLAST
        jsr StatWr
        inx                     ; S_CCHECK
        lda CTCHK
        jsr StatWr
        ldx #S_CPARTS
        lda QT
        cmp #CT_PARTS+1
        bcc .fits
        lda #$80                ; too big a town
.fits   jsr StatWr
        ldx #S_CPAGE            ; packed while the report was on show: that stays
        jsr StatRd
        tax
        lda #QS_DONE
        cpx #0
        beq .st
        lda #QS_WORDS
.st     sta QST
        lda #0
        sta QI
        rts

; ---------------------------------------------------------------- the words
; CtWords: half QI of the line over the hint, and then on: what the page is
; says which line, and what is done next.
        SUBROUTINE
CtWords ldx #S_CPARTS
        jsr StatRd
        sta QF0
        ldx #S_CPAGE
        jsr StatRd
        sta QF0+1
        ldy #0                  ; the report
        tax
        beq .k
        iny                     ; the town has to be packed
        lda QF0
        beq .k
        iny                     ; one of its codes
        lda QF0
        bpl .k
        iny                     ; too big
.k      sty QF1
        lda #64
        sta trow
        lda #12
        sta tlen
        lda #0
        ldx QI
        beq .half
        lda #12
.half   sta tcol
        cpy #2
        bne .rom
        cpx #1
        beq .count
.rom    clc
        adc CtLine,y
        sta tptr
        lda #>CtText
        sta tptr+1
        bne .draw
.count  ldx #11                 ; E, the code's number, OF, and how many
        lda #" "
.s      sta QEC,x
        dex
        bpl .s
        lda #"E"
        sta QEC
        ldx #2
        lda QF0+1
        jsr CtNum
        inx
        lda #"O"
        sta QEC,x
        inx
        lda #"F"
        sta QEC,x
        inx
        inx
        lda QF0
        jsr CtNum
        lda #QEC
        sta tptr
        lda #0
        sta tptr+1
.draw   jsr DrawStr
        inc QI
        lda QI
        cmp #2
        bcc .out
        ldy QF1
        lda CtThen,y
        sta QST
        lda #0
        sta QI
        cpy #1
        beq .out                ; the packing may have begun: QK says
        sta QK
.out    rts
CtThen  .byte QS_COPY, QS_CITY, QS_COPY, QS_DONE

; CtNum: A, 1 to 14, as characters at QEC + X. X goes past them.
CtNum   cmp #10
        bcc .one
        sbc #10
        pha
        lda #"1"
        sta QEC,x
        inx
        pla
.one    ora #"0"
        sta QEC,x
        inx
        rts

; ---------------------------------------------------------------- a code
; CtPart: code S_CPAGE's bytes to where pack.inc reads the report from: four
; that say whose town it is and which code this is, and its share of the
; packed town. 8 a unit.
        SUBROUTINE
CtPart  lda QI
        bne .copy
        sta CPJ
        sta CPLO
        sta CPHI
        ldx #S_CPARTS
        jsr StatRd
        sta CPN
        ldx #S_CPAGE
        jsr StatRd
        tax
        cmp CPN                 ; the last code has what is left
        lda #CT_PART
        sta CPN
        txa
        pha
        bcc .where
        ldx #S_CLAST
        jsr StatRd
        sta CPN
.where  pla
        tax
        dex
        stx QT2
        beq .at
.add    clc
        lda CPLO
        adc #CT_PART
        sta CPLO
        bcc .a
        inc CPHI
.a      dex
        bne .add
.at     ldx #S_CHANCE
        jsr StatRd
        jsr CtPut
        lda YEAR
        jsr CtPut
        ldx #S_CPARTS
        jsr StatRd
        sta QT
        lda QT2
        asl
        asl
        asl
        asl
        ora QT
        jsr CtPut
        ldx #S_CCHECK
        jsr StatRd
        jsr CtPut
        inc QI
        rts
.copy   lda #8
        sta QT
.b      lda CPLO
        ldx CPHI
        jsr CtAt
        jsr LotRd
        jsr CtPut
        inc CPLO
        bne .c
        inc CPHI
.c      dec CPN
        beq .end
        dec QT
        bne .b
        rts
.end    ldx CPJ                 ; the letters: #, A, a full stop, and 4 for every 3 bytes
        txa
        inx
        inx
        inx
        stx PKLEN
        sec
.three  inc PKLEN
        sbc #3
        beq .n
        bcs .three
.n      lda #0                  ; one more byte of 0: the last letter's spare bits come from it
        jsr CtPut
        lda #0
        sta QI
        sta PKJ
        sta PKBITS
        lda #$40                ; the mark of a piece of any letters, before their count
        sta PKCAR
        sta PKP                 ; not 0: the full stop
        lda #QS_TEXT
        sta QST
        rts

; CtPut: A is the code's next byte.
CtPut   tax
        lda #RAM_REP
        sta lb
        lda CPJ
        inc CPJ
        sta lp
        lda #>STATS
        sta lp+1
        txa
        jmp LotWr

        CT_TABLE
        ECHO "slice 11, the town's codes:", [$F7EE - *]d, "bytes free"
        ds [$F7EE - *], $FF
        lda #SL_CITY            ; code.inc's HopCity comes in here, at the jmp
        sta curslice
        sta $3F
        jmp CityWork
        ds [$F800 - *], $FF
