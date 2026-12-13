; Seed: copy the starting world from ROM to the world's RAM, 12 lots a unit,
; clear the town's kept numbers, then go to the block. RESET in the block comes back here. The world is
; bare land. With the right difficulty switch at A the starter town is laid
; over it: a road, a power station and ten marked lots.

SEED_TICKS      = 20
SEED_UNITS      = WORLD_W * WORLD_H / 12

        SUBROUTINE
SeedInit
        lda #<World
        sta SSRC
        lda #>World
        sta SSRC+1
        lda #$00
        sta lpw
        lda #$F4                ; the write half of the RAM
        sta lpw+1
        lda #SEED_UNITS
        sta SLEFT
        rts

        SUBROUTINE
SeedWork
.again  lda SLEFT
        bmi .out                ; done
        bne .more
        TIME_LEFT 36
        bcc .out
        jsr SeedStats
        bit SWCHB               ; bit 7: the right difficulty switch
        bpl .go
        jsr SeedStarter
.go     lda #$80
        sta SLEFT
        lda #ROOM_BLOCK
        sta nextroom
        rts
.more   TIME_LEFT SEED_TICKS
        bcc .out
        jsr SeedUnit
        jmp .again
.out    rts

        SUBROUTINE
SeedUnit
        dec SLEFT
        lda #12
        sta SCNT
.lot    ldy #0
        lda (SSRC),y
        jsr LotWr
        inc SSRC
        bne .a
        inc SSRC+1
.a      inc lpw
        bne .b
        inc lpw+1
.b      dec SCNT
        bne .lot
        rts

        SUBROUTINE
SeedStarter
        lda #STARTER_N-1
        sta SCNT
.lot    ldx SCNT
        lda StartLo,x
        sta lpw
        lda StartHi,x
        sta lpw+1
        lda StartLot,x
        jsr LotWr
        dec SCNT
        bpl .lot
        rts

; The town's kept numbers start at 0, with no grade yet.
        SUBROUTINE
SeedStats
        ldx #NSTATS-2
        stx SCNT
.zero   ldx SCNT
        lda #0
        jsr StatWr
        dec SCNT
        bpl .zero
        ldx #S_GRADE
        lda #NO_GRADE
        jmp StatWr
