; Seed: lay the starting world out in the world's RAM, 32 lots a unit, clear
; the town's kept numbers, then go to the block. RESET in the block comes
; goes to the title screen, and fire there comes here. The world is bare
; land, kept in ROM at 2 bits a lot. On the easy level the starter town is
; laid over it: a road, a power station and ten marked lots.

SEED_TICKS      = 24            ; a unit is 21.2 ticks at most, measured by run_rom.py

        SUBROUTINE
SeedInit
        lda #<World
        sta SSRC
        lda #>World
        sta SSRC+1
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
        rts

        SUBROUTINE
SeedWork
.again  lda SBANKS
        bmi .out                ; done
        beq .stats
        cmp #$40
        beq .town
        TIME_LEFT SEED_TICKS
        bcc .out
        jsr SeedUnit
        jmp .again
.stats  TIME_LEFT 26
        bcc .out
        jsr SeedStats
        lda #$40
        sta SBANKS
        lda #STARTER_N-1
        sta SCNT
.town   TIME_LEFT SEED_TICKS
        bcc .out
        ldx #S_LEVEL            ; the starter town, on the easy level, 8 lots a unit
        jsr StatRd
        cmp #LEVEL_EASY
        bne .go
        jsr SeedStarter
        lda SCNT
        bpl .town
.go     lda #$FF
        sta SBANKS
        lda #ROOM_BLOCK
        sta nextroom
.out    rts

        SUBROUTINE
SeedUnit
        ldy #7
.copy   lda (SSRC),y
        sta tbuf,y
        dey
        bpl .copy
        clc
        lda SSRC
        adc #8
        sta SSRC
        bcc .a
        inc SSRC+1
.a      jsr LotFill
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
        ldx #S_SUBJ+2           ; no grades yet
.none   lda #NO_GRADE
        jsr StatWr
        dex
        cpx #S_SUBJ
        bcs .none
        ldx #S_GRADE
        lda #NO_GRADE
        jmp StatWr
