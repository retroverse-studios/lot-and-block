; Seed: copy the sample world from ROM to the world's RAM, 12 lots a unit,
; then go to the block. RESET in the block comes back here.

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
        bne .more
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
