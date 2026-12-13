; Block: one block of the town, 12 lots by 8, each an 8 by 8 picture.
; When nothing needs drawing, the time left in each frame goes to the rules
; (sim.inc), which work the town out a lot at a time.
; The stick moves a cursor from lot to lot, and off an edge to the next
; block. Fire builds with the tool chosen. Fire held with left or right, or
; SELECT, chooses the tool. RESET lays the sample world out again.
; The REPORT tool puts the report card (card.inc) over the block until fire
; is pressed again, and the town waits while it is up.

B_DRAW_TICKS    = 17            ; drawing one lot: 15 ticks at most, measured by run_rom.py, and 2 to spare
B_SIM_TICKS     = 32            ; one step of the rules, the year's sums with it: measured the same way
B_TEXT_TICKS    = TEXT_TICKS+10 ; half a line of text made of several pieces
B_CARD_TICKS    = 29            ; a piece of the report card: 26.3 ticks at most, measured the same way
B_SPEED         = 8             ; lots a frame: a month, 864 lots, takes 108 frames, nearly two seconds

; Called once when the room is entered. The picture is already clear.
        SUBROUTINE
BlockInit
        lda #1
        sta BX                  ; the middle block, where the town is
        sta BY
        sta RPT
        sta BLINK
        lda #5
        sta CX
        lda #3
        sta CY
        lda #0
        sta TOOL
        sta FDOWN
        sta FUSED
        sta SND
        sta CARD
        ldx #SIMZP_END-SIMZP-1  ; the rules start afresh
.zero   sta SIMZP,x
        dex
        bpl .zero
        lda #$A5
        sta RND
        lda #B_SPEED
        sta SPEED
        lda #<START_FUNDS
        sta FUNDS
        lda #>START_FUNDS
        sta FUNDS+1
        lda #START_RATE
        sta RATE
; BlockFlip: draw the whole block again, and its text.
BlockFlip
        lda #0
        sta DX
        sta DY
        sta QN
        lda #$3F
        sta TD
        rts

; Called twice a frame. A = 0 the first time: read the controls then.
        SUBROUTINE
BlockWork
        cmp #0
        bne .units
        lda SPEED
        sta SIMN
        jsr BlockSwitches
        lda CARD
        beq .play
        jsr CardInput           ; the report card is up: the town waits
        jmp .units
.play   jsr BlockInput
        jsr BlockTick
.units  lda CARD
        beq .lots
        cmp #CARD_PIECES+1      ; the card, a piece a unit, until it is all drawn
        bcs .done
        TIME_LEFT B_CARD_TICKS
        bcc .done
        jsr CardCall
        jmp .units
.done   rts
.lots   lda QN                  ; lots that changed come first
        beq .full
        TIME_LEFT B_DRAW_TICKS
        bcc .out
        dec QN
        ldx QN
        ldy QY,x
        lda QX,x
        tax
        jsr BlockDrawLot
        jmp .units
.full   lda DY                  ; then the whole block, if it is being drawn
        cmp #8
        bcs .text
        TIME_LEFT B_DRAW_TICKS
        bcc .out
        ldx DX
        ldy DY
        jsr BlockDrawLot
        inc DX
        lda DX
        cmp #12
        bcc .units
        lda #0
        sta DX
        inc DY
        jmp .units
.text   lda TD                  ; then the text, half a line a unit
        beq .sim
        TIME_LEFT B_TEXT_TICKS
        bcc .out
        jsr TextCall
        jmp .text
.sim    lda QN                  ; and what is left goes to the rules, a lot a unit,
        bne .out                ; while nothing waits to be drawn,
        lda DEBT
        cmp #2
        bcs .out                ; and the town is not bankrupt
        lda SIMN                ; and only so many a frame, or the months fly by
        beq .out
        TIME_LEFT B_SIM_TICKS
        bcc .out
        dec SIMN
        jsr SimCall
        lda TD
        beq .sim
.out    rts

; The console's switches. TV type: colour is lamp yellow on black, black and
; white is the kit's green. Left difficulty: B is the solid picture, which
; flickers, and A is scanlines.
        SUBROUTINE
BlockSwitches
        lda SWCHB
        and #$40
        eor #$40
        sta flicker
        ldx #LAMP
        lda SWCHB
        and #$08
        bne .set
        ldx #GREEN
.set    stx COLUP0
        stx COLUP1
        rts

; The cursor blinks, and a sound ends.
        SUBROUTINE
BlockTick
        inc BLINK
        lda BLINK
        and #$0F
        bne .snd
        ldx CX
        ldy CY
        jsr BlockQueue
.snd    lda MSG                 ; the year's news goes after a while. A bankrupt town's stays
        beq .nomsg
        lda DEBT
        cmp #2
        bcs .nomsg
        dec MSG
        bne .nomsg
        lda TD
        ora #$04                ; the lot's name back
        sta TD
.nomsg  lda SND
        beq .out
        dec SND
        bne .out
        lda #0
        sta AUDV0
.out    rts

; The controls.
        SUBROUTINE
BlockInput
        lda btnNew
        and #$01                ; RESET: the sample world again
        beq .noreset
        lda #ROOM_SEED
        sta nextroom
        rts
.noreset
        lda btnNew
        and #$02                ; SELECT: the next tool
        beq .nosel
        jsr BlockNextTool
.nosel  lda btnNew
        bpl .nofire
        lda #1                  ; fire goes down
        sta FDOWN
        lda #0
        sta FUSED
.nofire lda FDOWN
        beq .stick
        lda btn
        bmi .held
        lda #0                  ; fire let go: build, unless it chose a tool
        sta FDOWN
        lda FUSED
        bne .done
        jmp BlockBuild
.held   lda joyNew              ; fire held: left and right choose the tool
        bpl .hl
        jsr BlockNextTool
        lda #1
        sta FUSED
.hl     bit joyNew
        bvc .done
        jsr BlockPrevTool
        lda #1
        sta FUSED
.done   rts

.stick  lda joy
        bne .push
        lda #1                  ; nothing pushed
        sta RPT
        rts
.push   lda joyNew
        bne .first
        dec RPT                 ; held: move again after a wait
        bne .done
        lda #5
        bne .go
.first  lda #14
.go     sta RPT
        lda CX
        sta OX
        lda CY
        sta OY
        lda #0
        sta FLIP
        lda joy
        bpl .nr                 ; bit 7: right
        lda CX
        cmp #11
        bcc .r1
        lda BX
        cmp #2
        bcs .nr                 ; the world's edge
        inc BX
        lda #0
        sta CX
        inc FLIP
        bne .nr
.r1     inc CX
.nr     bit joy
        bvc .nl                 ; bit 6: left
        lda CX
        bne .l1
        lda BX
        beq .nl
        dec BX
        lda #11
        sta CX
        inc FLIP
        bne .nl
.l1     dec CX
.nl     lda joy
        and #$20                ; down
        beq .nd
        lda CY
        cmp #7
        bcc .d1
        lda BY
        cmp #2
        bcs .nd
        inc BY
        lda #0
        sta CY
        inc FLIP
        bne .nd
.d1     inc CY
.nd     lda joy
        and #$10                ; up
        beq .nu
        lda CY
        bne .u1
        lda BY
        beq .nu
        dec BY
        lda #7
        sta CY
        inc FLIP
        bne .nu
.u1     dec CY
.nu     lda #1                  ; show the cursor at once where it lands
        sta BLINK
        lda FLIP
        beq .same
        jmp BlockFlip
.same   ldx OX
        ldy OY
        jsr BlockQueue
        ldx CX
        ldy CY
        jsr BlockQueue
        lda TD
        ora #$04                ; the name of the lot under the cursor
        sta TD
        rts

        SUBROUTINE
BlockNextTool
        inc TOOL
        lda TOOL
        cmp #NTOOLS
        bcc .ok
        lda #0
        sta TOOL
.ok     lda TD
        ora #$01
        sta TD
        rts
BlockPrevTool
        dec TOOL
        bpl .ok
        lda #NTOOLS-1
        sta TOOL
        bne .ok

; The controls while the report card is up: fire puts the block back, and
; RESET starts again.
        SUBROUTINE
CardInput
        lda btnNew
        and #$01
        beq .noreset
        lda #ROOM_SEED
        sta nextroom
        rts
.noreset
        lda btnNew
        bpl .stay
        lda #0
        sta CARD
        jmp BlockFlip
.stay   rts

; BlockQueue: draw the lot at X, Y again soon. Lots off the block, and more
; than the queue holds, are let go.
        SUBROUTINE
BlockQueue
        cpx #12
        bcs .no
        cpy #8
        bcs .no
        lda QN
        cmp #Q_SIZE
        bcs .no
        txa
        ldx QN
        sta QX,x
        tya
        sta QY,x
        inc QN
.no     rts

; BlockBuild: use the tool. REPORT shows the report card, bankrupt or not.
; TAX UP and TAX DOWN move the rate of tax. The rest put their kind of lot under the cursor, if the town can pay, and not
; on water. A bankrupt town builds nothing.
        SUBROUTINE
BlockBuild
        ldx TOOL
        cpx #T_REPORT
        bne .tool
        lda #1                  ; the report card, from its first piece
        sta CARD
        lda #0
        sta QN
        sta SND
        sta AUDV0
        rts
.tool   lda DEBT
        cmp #2
        bcs .no1
        cpx #T_TAXUP
        bcc .lot
        beq .up
        lda RATE                ; tax down
        beq .no1
        dec RATE
        bpl .taxed
.up     lda RATE
        cmp #9
        bcc .inc
.no1    jmp .no
.inc    inc RATE
.taxed  lda TD
        ora #$01
        sta TD
        jmp .tap
.lot    ldx CX
        ldy CY
        jsr BlockAt
        cmp #K_WATER
        beq .no
        ldx TOOL
        lda FUNDS               ; can the town pay?
        cmp CostLo,x
        lda FUNDS+1
        sbc CostHi,x
        bcc .no
        sec
        lda FUNDS
        sbc CostLo,x
        sta FUNDS
        lda FUNDS+1
        sbc CostHi,x
        sta FUNDS+1
        lda lp
        sta lpw
        lda lp+1
        ora #$04                ; the same lot in the write half
        sta lpw+1
        lda ToolKind,x
        jsr LotWr
        ldx CX                  ; the lot, and its neighbours: a road joins up
        ldy CY
        jsr BlockQueue
        ldx CX
        inx
        ldy CY
        jsr BlockQueue
        ldx CX
        dex
        ldy CY
        jsr BlockQueue
        ldx CX
        ldy CY
        iny
        jsr BlockQueue
        ldx CX
        ldy CY
        dey
        jsr BlockQueue
        lda TD
        ora #$06                ; the funds, and the lot's name
        sta TD
.tap    lda #8                  ; a tap
        sta AUDC0
        lda #10
        sta AUDF0
        lda #4
        sta SND
        bne .sound
.no     lda #6                  ; a low note: not here, or not now
        sta AUDC0
        lda #24
        sta AUDF0
        lda #10
        sta SND
.sound  lda #6
        sta AUDV0
        rts

; BlockAt: A = the kind of the lot at X, Y of the block shown, with lp on
; it and WX, WY its place in the world.
; BlockGet: the same for the lot at WX, WY. Off the world is kind 0.
        SUBROUTINE
BlockAt txa
        ldx BX
        clc
        adc Mul12,x
        sta WX
        sty WY
        lda BY
        asl
        asl
        asl
        clc
        adc WY
        sta WY
BlockGet
        ldx WX
        cpx #WORLD_W
        bcs .off
        ldy WY
        cpy #WORLD_H
        bcs .off
        txa
        clc
        adc RowLo,y
        sta lp
        lda RowHi,y
        adc #0
        sta lp+1
        jmp LotRd
.off    lda #0
        rts

; BlockDrawLot: draw the lot at X, Y of the block shown. A road's picture
; depends on which of its four neighbours are road. Grass, trees and water
; have two pictures each, in a chequer. The cursor's lot gets a frame.
        SUBROUTINE
BlockDrawLot
        stx PX
        sty PY
        jsr BlockAt
        sta SLOT
        cmp #K_ROAD
        bne .plain
        lda #ROAD_BASE
        sta MASK
        dec WY                  ; north
        jsr BlockGet
        cmp #K_ROAD
        bne .e
        inc MASK
.e      inc WY
        inc WX                  ; east
        jsr BlockGet
        cmp #K_ROAD
        bne .s
        lda MASK
        ora #2
        sta MASK
.s      dec WX
        inc WY                  ; south
        jsr BlockGet
        cmp #K_ROAD
        bne .w
        lda MASK
        ora #4
        sta MASK
.w      dec WY
        dec WX                  ; west
        jsr BlockGet
        cmp #K_ROAD
        bne .road
        lda MASK
        ora #8
        sta MASK
.road   lda MASK
        bne .tile
.plain  and #$0F
        cmp #K_ROAD
        bcs .big
        asl
        sta MASK
        lda PX                  ; WX and WY differ from PX and PY by even numbers
        eor PY
        and #1
        ora MASK
        bpl .tile
.big    cmp #K_POWER
        bcc .zone
        sbc #1                  ; a power station is tile 6, a park tile 7
        bne .tile
.zone   sbc #K_HOUSE-1          ; carry is clear: kind - 4
        asl
        asl
        sta MASK
        lda SLOT
        lsr
        lsr
        lsr
        lsr
        ora MASK                ; kind x 4 + size: twelve pictures
        asl
        asl
        asl
        tax
        ldy #0
.zcopy  lda ZTiles,x
        sta tbuf,y
        inx
        iny
        cpy #8
        bne .zcopy
        beq .cursor
.tile   asl
        asl
        asl
        tax
        ldy #0
.copy   lda Tiles,x
        sta tbuf,y
        inx
        iny
        cpy #8
        bne .copy
.cursor lda PX
        cmp CX
        bne .put
        lda PY
        cmp CY
        bne .put
        lda BLINK
        and #$10
        bne .put
        lda tbuf                ; the cursor's frame, turned over the picture
        eor #$FF
        sta tbuf
        lda tbuf+7
        eor #$FF
        sta tbuf+7
        ldx #6
.frame  lda tbuf,x
        eor #$81
        sta tbuf,x
        dex
        bne .frame
.put    ldx PX
        ldy PY
        jmp PutTile

Mul12   .byte 0, 12, 24, 36, 48, 60, 72, 84, 96
RowLo
N       SET 0
        REPEAT WORLD_H
        .byte <($F000 + N * WORLD_W)
N       SET N + 1
        REPEND
RowHi
N       SET 0
        REPEAT WORLD_H
        .byte >($F000 + N * WORLD_W)
N       SET N + 1
        REPEND
