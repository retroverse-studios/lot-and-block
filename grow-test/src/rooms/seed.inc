; Seed: draw the land in the world's RAM, clear the town's kept numbers, then
; go to the block. RESET in the block goes to the title screen, and fire
; there comes here.
;
; No map is kept. A land is drawn from a number: the world is cleared to
; grass, 32 lots a unit, then SeedGen draws woods, lakes and rivers, a
; small step at a time. tools/town.py has the same sum (world()), and the
; test compares the two. The lands' numbers and what each has are in
; world.inc, written by tools/town.py. The RANDOM land's number is how long
; the title screen was up.
; On the easy level the starter town is laid over the land: a road, a power
; station and ten marked lots.

SEED_TICKS      = 24            ; clearing: a unit is 21.2 ticks at most, measured by run_rom.py
GEN_TICKS       = 24            ; a step of drawing the land: a lake's five numbers are the longest

        SUBROUTINE
SeedInit
        lda #$00
        sta lp
        lda #$F0
        sta lp+1
        lda #RAM_WORLD
        sta lb
        lda #BANK_UNITS
        sta SLEFT
        lda #NBY
        sta SBANKS
        lda #1
        sta PH
        lda #0                  ; no half of the line of text drawn yet
        sta SCNT
        rts

        SUBROUTINE
SeedWork
        lda #INFO_COL           ; its line of text, and the block's until that has its own
        sta COLUP0
        sta COLUP1
        tax
        jsr TextCols
.again  lda SBANKS
        bmi .quit               ; done
        cmp #$40
        beq .town
        cmp #0
        bne .clear
        lda PH
        cmp #5
        bcs .stats
        TIME_LEFT GEN_TICKS
        bcc .out
        jsr SeedGen
        jmp .again
.clear  ldx SCNT                ; first a line of text, half at a time, so that the
        cpx #2                  ; screen is not black while the land is drawn
        bcs .grass
        TIME_LEFT TEXT_TICKS+2
        bcc .out
        jsr SeedSay
        jmp .again
.quit   rts
.grass  TIME_LEFT SEED_TICKS
        bcc .out
        jsr SeedUnit
        jmp .again
.stats  TIME_LEFT 34            ; 29.1 ticks, measured by run_rom.py
        bcc .out
        jsr SeedStats
        lda #$40
        sta SBANKS
        lda #STARTER_N-1
        sta SCNT
.town   lda SCNT
        bmi .go                 ; the starter town is laid
        TIME_LEFT SEED_TICKS
        bcc .out
        ldx #S_LEVEL            ; the starter town, on the easy level, 8 lots a unit
        jsr StatRd
        cmp #LEVEL_EASY
        bne .go
        jsr SeedStarter
        lda SCNT
        bpl .town
.go     TIME_LEFT TERM_TICKS
        bcc .out
        jsr SeedTerm
        lda #$FF
        sta SBANKS
        lda #ROOM_BLOCK
        sta nextroom
.out    rts

; SeedTerm: what the choice of years comes to: the goal, the years to a bar,
; and the years of the pictures. No year is kept yet, RESET is not held and
; the office's NEW TOWN says NO.
TERM_TICKS      = 20            ; 10 at most, measured
        SUBROUTINE
SeedTerm
        ldx #S_HOLD
        ldy #S_CHFIN+1
        jsr StatZero
        ldx #S_TERM
        jsr StatRd
        tay
        lda TermTop,y           ; the people's chart starts with a top that holds the goal
        sta RLO
        tya
        asl
        asl
        asl
        sta RHI
        ldx #S_PTOP
        lda RLO
        jsr StatWr
        ldx #S_GOALL
.next   ldy RHI
        lda TermTab,y
        jsr StatWr
        inc RHI
        inx
        cpx #S_GOALY+1
        bne .next
        lda #0                  ; S_NOTED
        jmp StatWr

; SeedSay: half X of the line of text.
SeedSay inc SCNT
        lda #32
        sta trow
        lda SeedCol,x
        sta tcol
        lda SeedText,x
        sta tptr
        lda #>SeedLine
        sta tptr+1
        lda #12
        sta tlen
        jmp DrawStr
SeedCol .byte 0, 12
SeedText .byte <SeedLine, <(SeedLine+12)
SeedLine .byte "   SURVEYING THE LAND   "
        IF >SeedLine != >(SeedLine+12)
            ECHO "SeedLine crosses a page"
            ERR
        ENDIF

; SeedUnit: 32 lots of grass.
        SUBROUTINE
SeedUnit
        ldy #7
        lda #0
.zero   sta tbuf,y
        dey
        bpl .zero
        jsr LotFill
        clc
        lda lp
        adc #32
        sta lp
        bcc .b
        inc lp+1
.b      dec SLEFT
        bne .out
        lda #BANK_UNITS         ; the next bank, from its start
        sta SLEFT
        lda #$00
        sta lp
        lda #$F0
        sta lp+1
        inc lb
        dec SBANKS
.out    rts

; SeedGen: one step of drawing the land.
        SUBROUTINE
SeedGen lda PH
        cmp #2
        beq .woods
        bcc .what
        cmp #3
        bne .rivers
        jmp SeedLake
.rivers jmp SeedRiver
.what   ldx #S_RSEED            ; what the land has. The RANDOM land's number was kept
        jsr StatRd              ; by the title screen,
        sta RLO
        inx
        jsr StatRd
        sta RHI
        ldx #S_LAND
        jsr StatRd
        tax
        cpx #L_RANDOM
        beq .random
        lda LandLo,x            ; and the others have their own
        sta RLO
        lda LandHi,x
        sta RHI
        lda LandClumps,x
        sta PCL
        lda LandLakes,x
        sta PLK
        lda LandSize,x
        sta PSZ
        lda LandRivers,x
        sta PRIV
        jmp .start
.random lda RLO                 ; never 0: the register would stay there
        ora RHI
        bne .ok
        inc RLO
.ok     jsr SeedByte            ; and chance says what it has
        and #127
        sta PCL
        jsr SeedByte
        and #3
        sta PLK
        jsr SeedByte
        and #1
        clc
        adc PLK
        sta PLK
        jsr SeedByte
        and #1
        sta PSZ
        jsr SeedByte
        and #31
        sta PRIV
.start  lda #0
        sta GN
        sta RUNN
        sta RBIT
        sta RLEFT
        inc PH
        rts
.woods  lda GN                  ; woods: each clump is a walk of CLUMP trees
        bne .tree
        lda PCL
        bne .clump
        inc PH                  ; no more: the lakes
        rts
.clump  jsr SeedByte            ; where it starts: across,
        and #127
        cmp #WORLD_W
        bcs .wout               ; off the world: another number, next step
        sta GX
        jsr SeedByte            ; and down
        and #63
        sta GY
        lda #CLUMP
        sta GN
        dec PCL
.wout   rts
.tree   lda GX
        sta WX
        lda GY
        sta WY
        lda #1                  ; a tree
        jsr SeedPut
        jsr SeedTwo             ; and a lot on, any of four ways
        tax
        beq .n
        dex
        beq .e
        dex
        beq .s
        dec GX
        jmp .walked
.n      dec GY
        jmp .walked
.e      inc GX
        jmp .walked
.s      inc GY
.walked dec GN
        rts

; A lake: a middle and a size, by chance, then a row at a time, each as wide
; as a circle's is there and a lot more now and then. One too near the block
; the game starts in is not drawn, and another is tried.
        SUBROUTINE
SeedLake
        lda RUNN
        beq .row
        lda GX                  ; a lot of the row
        sta WX
        lda GY
        sta WY
        lda #K_WATER
        jsr SeedPut
        inc GX
        dec RUNN
        rts
.row    lda GN
        beq .new
        sec                     ; the next row: how far from the middle,
        lda LDY
        sbc LR
        bcs .below
        eor #$FF
        adc #1
.below  sta WX
        sec
        lda LR
        sbc #3
        tax
        clc
        lda CircOff,x
        adc WX
        tax
        jsr SeedTwo             ; (X is kept)
        and #1
        clc
        adc Circ,x
        sta WX                  ; half its width
        sec
        lda LCX
        sbc WX
        sta GX
        lda WX
        asl
        adc #1
        sta RUNN
        clc
        lda LCY
        adc LDY
        sec
        sbc LR
        sta GY
        inc LDY
        dec GN
        rts
.new    lda PLK
        bne .roll
        inc PH                  ; no more: the rivers
        rts
.roll   jsr SeedByte
        and #63
        sta LCX
        jsr SeedByte
        and #15
        clc
        adc LCX
        adc #8
        sta LCX
        jsr SeedByte
        and #31
        sta LCY
        jsr SeedByte
        and #15
        clc
        adc LCY
        adc #8
        sta LCY
        jsr SeedByte
        and #3
        clc
        adc PSZ
        adc #3
        sta LR
        clc                     ; too near the start?
        lda LCX
        adc LR
        adc #1
        cmp #HOME_X0
        bcc .far
        sec
        lda LCX
        sbc LR
        sbc #1
        bcc .near1              ; off the west edge is not past the start's east
        cmp #HOME_X1+1
        bcs .far
.near1  clc
        lda LCY
        adc LR
        cmp #HOME_Y0
        bcc .far
        sec
        lda LCY
        sbc LR
        cmp #HOME_Y1+1
        bcs .far
        rts                     ; yes: another, next step
.far    dec PLK
        lda #0
        sta LDY
        lda LR
        asl
        adc #1
        sta GN
        rts

; A river: it starts somewhere in its band and goes the length of the
; world, a lot or none to either side each step, never leaving the band.
        SUBROUTINE
SeedRiver
        lda RLEFT
        bne .step
.find   ldx RBIT                ; the next river this land has
        cpx #4
        bcc .look
        inc PH                  ; none: the land is drawn
        rts
.look   inc RBIT
        lda PRIV
        and RiverBit,x
        beq .find
        lda BandLo,x
        sta RMIN
        lda BandHi,x
        sta RMAX
        lda #0
        sta RT
        ldy #WORLD_H
        cpx #2
        bcc .down
        lda #2
        ldy #WORLD_W
.down   sta RVER
        sty RLEFT
        jsr SeedByte
        and #15
        clc
        adc RMIN
        sta RP
        rts
.step   ldx #2                  ; its lots across: two, or three
        lda PRIV
        and #$10
        beq .two
        inx
.two    stx GN
        lda RP
        sta GX
.lot    lda RVER
        bne .across
        lda GX
        sta WX
        lda RT
        sta WY
        jmp .put
.across lda RT
        sta WX
        lda GX
        sta WY
.put    lda #K_WATER
        jsr SeedPut
        inc GX
        dec GN
        bne .lot
        jsr SeedTwo             ; and it wanders
        beq .less
        cmp #1
        bne .on
        lda RP
        cmp RMAX
        bcs .on
        inc RP
        bne .on
.less   lda RMIN
        cmp RP
        bcs .on
        dec RP
.on     inc RT
        dec RLEFT
        rts
RiverBit .byte 1, 2, 4, 8

; SeedPut: the lot at WX, WY becomes A, if it is in the world.
        SUBROUTINE
SeedPut pha
        lda WX
        cmp #WORLD_W
        bcs .off
        lda WY
        cmp #WORLD_H
        bcs .off
        jsr SimGet
        pla
        jmp LotWr
.off    pla
        rts

; Chance for lands: a 16-bit shift register. SeedByte: eight steps, and A =
; its low byte. SeedTwo: two steps, and A = its low two bits. X is kept by
; SeedTwo only.
        SUBROUTINE
SeedByte
        ldx #8
.step   lsr RHI
        ror RLO
        bcc .no
        lda RHI
        eor #$B4
        sta RHI
.no     dex
        bne .step
        lda RLO
        rts
SeedTwo lsr RHI
        ror RLO
        bcc .a
        lda RHI
        eor #$B4
        sta RHI
.a      lsr RHI
        ror RLO
        bcc .b
        lda RHI
        eor #$B4
        sta RHI
.b      lda RLO
        and #3
        rts

        SUBROUTINE
SeedStarter
        lda #8
        sta SLEFT
.lot    ldx SCNT
        lda StartLo,x
        sta lp
        lda StartHi,x
        sta lp+1
        clc
        lda StartB,x
        adc #RAM_WORLD
        sta lb
        lda StartLot,x
        jsr LotWr
        dec SCNT
        bmi .out
        dec SLEFT
        bne .lot
.out    rts

; The town's kept numbers start at 0, with no grade yet.
        SUBROUTINE
SeedStats
        ldx #NSTATS-2
.zero   lda #0
        jsr StatWr
        dex
        bpl .zero
        ldx #S_WON              ; the goal, the news and the services
        ldy #S_END
        jsr StatZero
        ldx #S_VAL
        ldy #S_CARN+1           ; and no cars
        jsr StatZero
        ldx #S_SUBJ+3           ; no grades yet
.none   lda #NO_GRADE
        jsr StatWr
        dex
        cpx #S_SUBJ
        bcs .none
        ldx #S_SHOW             ; the map shows the plain world
        lda #0
        jsr StatWr
        ldx #S_SNAPN            ; and no picture of the town is taken yet
        ldy #S_SLIDE+1
        jsr StatZero
        ldx #S_GRADE
        lda #NO_GRADE
        jmp StatWr
