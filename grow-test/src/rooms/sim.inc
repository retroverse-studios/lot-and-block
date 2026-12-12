; The rules: how the town grows. tools/town.py has the same rules in Python
; (class Town), and the test runs the two side by side.
;
; SimLot looks at one lot and moves on, left to right and top to bottom. A
; pass over the whole world is a month, and SimMonth does the month's sums.
; This slice is not the block's, so it has its own copies of the few small
; routines it shares with it.

        SUBROUTINE
SimLot  ldx SWX
        stx WX
        ldy SWY
        sty WY
        jsr SimGet
        sta SLOT
        and #$0F
        cmp #K_POWER
        bne .notpower
        inc CSTN
        jmp .next
.notpower
        cmp #K_HOUSE
        bcc .tonext
        cmp #K_WORKS+1
        bcc .ours
.tonext jmp .next
.ours   sbc #K_HOUSE-1          ; carry is clear: kind - 4
        asl
        sta ZK                  ; 0 house, 2 shop, 4 works
        tax
        lda SLOT
        lsr
        lsr
        lsr
        lsr
        sta LVL
        clc                     ; count its size
        adc CNT,x
        sta CNT,x
        bcc .counted
        inc CNT+1,x
.counted
        lda RND                 ; one pass in four, by chance
        lsr
        bcc .r
        eor #$B8
.r      sta RND
        and #3
        bne .tonext
        lda #0
        sta ACC
        sta DIRT
        dec WY                  ; north
        jsr SimLook
        inc WY
        inc WX                  ; east
        jsr SimLook
        dec WX
        inc WY                  ; south
        jsr SimLook
        dec WY
        dec WX                  ; west
        jsr SimLook
        inc WX
        lda ACC
        bne .road
        lda LVL                 ; no road: it shrinks
        beq .next
        dec LVL
        bpl .write
.road   lda ZK
        lsr
        tax
        lda WANT,x
        beq .next
        lda LVL
        cmp #3
        bcs .next
        cmp #0
        beq .grow               ; a marked lot is always built on
        lda POWOK
        beq .next               ; bigger needs power
        cpx #0
        bne .grow
        lda DIRT                ; and a house beside a works stays small
        bne .next
.grow   inc LVL
.write  jsr SimGet              ; lp back on the lot
        lda lp
        sta lpw
        lda lp+1
        ora #$04
        sta lpw+1
        lda LVL
        asl
        asl
        asl
        asl
        sta SLOT
        lda ZK
        lsr
        clc
        adc #K_HOUSE
        ora SLOT
        jsr LotWr
        ldx BX                  ; draw it again, if it is in the block shown
        sec
        lda WX
        sbc SimMul12,x
        cmp #12
        bcs .next
        tax
        lda BY
        asl
        asl
        asl
        sta SLOT
        sec
        lda WY
        sbc SLOT
        cmp #8
        bcs .next
        tay
        lda QN
        cmp #Q_SIZE
        bcs .next
        txa
        ldx QN
        sta QX,x
        tya
        sta QY,x
        inc QN
.next   inc SWX
        lda SWX
        cmp #WORLD_W
        bcc .out
        lda #0
        sta SWX
        inc SWY
        lda SWY
        cmp #WORLD_H
        bcc .out
        lda #0
        sta SWY
        jmp SimMonth
.out    rts

; SimLook: note whether the lot at WX, WY is a road, or a built works.
        SUBROUTINE
SimLook jsr SimGet
        cmp #K_ROAD
        bne .notroad
        inc ACC
        rts
.notroad
        cmp #$16                ; a works of size 1 or more
        bcc .out
        and #$0F
        cmp #K_WORKS
        bne .out
        inc DIRT
.out    rts

; SimGet: A = the lot at WX, WY, with lp on it. Off the world is 0.
        SUBROUTINE
SimGet  ldx WX
        cpx #WORLD_W
        bcs .off
        ldy WY
        cpy #WORLD_H
        bcs .off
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

; SimMonth: the month's sums. This pass's counts become the town's, and
; from them what the town wants next month:
;   houses  while people < 2 x (shops + works) + 4
;   shops   while 3 x shops < people
;   works   while 3 x works < people
;   and power is enough while people + shops + works < stations x POWER_CAP.
; All in sizes, 16 bits. T is t0 and mb, U is pSL and pSH.
T       = t0
TH      = mb
U       = pSL
UH      = pSH
        SUBROUTINE
SimMonth
        inc MONTH
        ldx #5
.copy   lda CNT,x
        sta POP,x
        lda #0
        sta CNT,x
        dex
        bpl .copy
        lda CSTN
        sta STN
        lda #0
        sta CSTN
        sta WANT
        sta WANT+1
        sta WANT+2
        sta POWOK
        clc                     ; T = shops + works
        lda SHOPS
        adc WORKS
        sta T
        lda SHOPS+1
        adc WORKS+1
        sta TH
        clc                     ; U = T + people, for the power
        lda T
        adc POP
        sta U
        lda TH
        adc POP+1
        sta UH
        asl T                   ; T = 2 x T + 4
        rol TH
        clc
        lda T
        adc #4
        sta T
        bcc .h
        inc TH
.h      lda POP                 ; people < T ?
        cmp T
        lda POP+1
        sbc TH
        bcs .shops
        inc WANT
.shops  ldx #0                  ; 3 x shops < people ?
        jsr SimThrice
        bcs .works
        inc WANT+1
.works  ldx #2
        jsr SimThrice
        bcs .power
        inc WANT+2
.power  lda STN                 ; T = stations x POWER_CAP, which is 48: x 16, x 3
        sta T
        lda #0
        sta TH
        ldx #4
.x16    asl T
        rol TH
        dex
        bne .x16
        lda T
        sta WX
        lda TH
        sta WY
        asl T
        rol TH
        clc
        lda T
        adc WX
        sta T
        lda TH
        adc WY
        sta TH
        lda U                   ; people + shops + works < T ?
        cmp T
        lda UH
        sbc TH
        bcs .done
        inc POWOK
.done   lda TD                  ; the people, the lot's size and the wants may have changed
        ora #$0E
        sta TD
        rts

; SimThrice: carry clear if 3 x the count at SHOPS+X is less than people.
        SUBROUTINE
SimThrice
        lda SHOPS,x
        asl
        sta T
        lda SHOPS+1,x
        rol
        sta TH
        clc
        lda T
        adc SHOPS,x
        sta T
        lda TH
        adc SHOPS+1,x
        sta TH
        lda T
        cmp POP
        lda TH
        sbc POP+1
        rts

        IF POWER_CAP != 48
            ECHO "SimMonth multiplies by 48: change it with POWER_CAP"
            ERR
        ENDIF

SimMul12 .byte 0, 12, 24
SimRowLo
N       SET 0
        REPEAT WORLD_H
        .byte <($F000 + N * WORLD_W)
N       SET N + 1
        REPEND
SimRowHi
N       SET 0
        REPEAT WORLD_H
        .byte >($F000 + N * WORLD_W)
N       SET N + 1
        REPEND
