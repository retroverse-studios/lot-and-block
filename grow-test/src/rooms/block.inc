; Block: one block of the town, 12 lots by 8, each an 8 by 8 picture.
; When nothing needs drawing, the time left in each frame goes to the rules
; (sim.inc), which work the town out a lot at a time.
; The stick moves a cursor from lot to lot, and off an edge to the next
; block. Fire builds with the tool chosen. Fire held with left or right, or
; SELECT, chooses the tool. RESET lays the sample world out again.

B_DRAW_TICKS    = 17            ; drawing one lot: 15 ticks at most, measured by run_rom.py, and 2 to spare
B_SIM_TICKS     = 16            ; one step of the rules, the month's sums with it: measured the same way
B_TEXT_TICKS    = TEXT_TICKS+10 ; half a line of text made of several pieces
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
        ldx #SIMZP_END-SIMZP-1  ; the rules start afresh
.zero   sta SIMZP,x
        dex
        bpl .zero
        lda #$A5
        sta RND
        lda #B_SPEED
        sta SPEED
; BlockFlip: draw the whole block again, and its text.
BlockFlip
        lda #0
        sta DX
        sta DY
        sta QN
        lda #$0F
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
        jsr BlockInput
        jsr BlockTick
.units  lda QN                  ; lots that changed come first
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
        jsr BlockText
        jmp .text
.sim    lda QN                  ; and what is left goes to the rules, a lot a unit,
        cmp #3                  ; while the queue has room for what they change
        bcs .out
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
.snd    lda SND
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

; BlockBuild: put the tool's kind of lot under the cursor. Not on water.
        SUBROUTINE
BlockBuild
        ldx CX
        ldy CY
        jsr BlockAt
        cmp #K_WATER
        beq .no
        lda lp
        sta lpw
        lda lp+1
        ora #$04                ; the same lot in the write half
        sta lpw+1
        ldx TOOL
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
        ora #$04
        sta TD
        lda #8                  ; a tap
        sta AUDC0
        lda #10
        sta AUDF0
        lda #4
        sta SND
        bne .sound
.no     lda #6                  ; a low note: not here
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

; BlockText: draw one of the half lines asked for in TD.
;   > HOUSE     POP 0012  B2
;   ON HOUSE   2NEED HSW PWR
        SUBROUTINE
BlockText
        lda TD
        lsr
        bcc .t1
        lda TD                  ; the tool
        and #$FE
        sta TD
        ldx TOOL
        clc
        lda #<ToolName
        adc Mul12,x
        sta tptr
        lda #>ToolName
        adc #0
        sta tptr+1
        lda #ST_ROW
        sta trow
        lda #0
        sta tcol
        lda #12
        sta tlen
        jmp DrawStr
.t1     lsr
        bcc .t2
        lda TD                  ; the people, and the block's name
        and #$FD
        sta TD
        lda #ST_ROW
        sta trow
        lda #12
        sta tcol
        STR BlockPop, 4
        jsr BlockDigits
        lda #16
        sta tcol
        lda #4
        jsr BlockZp
        clc
        lda BX
        adc #"A"
        sta DIG
        clc
        lda BY
        adc #"1"
        sta DIG+1
        lda #22
        sta tcol
        lda #2
        jmp BlockZp
.t2     lsr
        bcc .t3
        lda TD                  ; what is under the cursor, and its size
        and #$FB
        sta TD
        ldx CX
        ldy CY
        jsr BlockAt
        sta SLOT
        and #$0F
        tax
        clc
        lda #<KindName
        adc Mul10,x
        sta tptr
        lda #>KindName
        adc #0
        sta tptr+1
        lda #KN_ROW
        sta trow
        lda #0
        sta tcol
        lda #10
        sta tlen
        jsr DrawStr
        lda #" "
        sta DIG
        sta DIG+1
        lda SLOT
        and #$0F
        cmp #K_HOUSE
        bcc .nosize
        cmp #K_WORKS+1
        bcs .nosize
        lda SLOT
        lsr
        lsr
        lsr
        lsr
        ora #"0"
        sta DIG+1
.nosize lda #10
        sta tcol
        lda #2
        jmp BlockZp
.t3     lda TD                  ; what the town wants: houses, shops, works, power
        and #$F7
        sta TD
        lda #KN_ROW
        sta trow
        lda #12
        sta tcol
        STR BlockNeed, 4
        lda #" "
        sta DIG
        ldx #0
        jsr BlockNeedChar
        sta DIG+1
        lda #16
        sta tcol
        lda #2
        jsr BlockZp             ; " H"
        ldx #1
        jsr BlockNeedChar
        sta DIG
        ldx #2
        jsr BlockNeedChar
        sta DIG+1
        lda #18
        sta tcol
        lda #2
        jsr BlockZp             ; "SW"
        lda #20
        sta tcol
        lda POWOK               ; power is spelt out: P could be a park
        bne .nopwr
        STR BlockPwr, 4
        rts
.nopwr  STR BlockNoPwr, 4
        rts

; BlockNeedChar: A = the letter for want X (0 house, 1 shop, 2 works) if the
; town wants it, or a space.
        SUBROUTINE
BlockNeedChar
        lda WANT,x
        beq .blank
        lda NeedChar,x
        rts
.blank  lda #" "
        rts

; BlockZp: draw A characters from DIG at tcol.
        SUBROUTINE
BlockZp sta tlen
        lda #DIG
        sta tptr
        lda #0
        sta tptr+1
        jmp DrawStr

; BlockDigits: POP as four characters in DIG. Each size is a household.
        SUBROUTINE
BlockDigits
        lda POP
        sta WX
        lda POP+1
        sta WY
        ldx #0
.place  ldy #"0"
.sub    sec
        lda WX
        sbc TenLo,x
        pha
        lda WY
        sbc TenHi,x
        bcc .done
        sta WY
        pla
        sta WX
        iny
        bne .sub
.done   pla
        sty DIG,x
        inx
        cpx #3
        bne .place
        lda WX
        ora #"0"
        sta DIG+3
        rts

TenLo   .byte <1000, <100, <10
TenHi   .byte >1000, >100, >10
BlockPop  .byte "POP "
BlockNeed .byte "NEED"
NeedChar  .byte "HSW"
BlockPwr  .byte " PWR"
BlockNoPwr .byte "    "
Mul10   .byte 0, 10, 20, 30, 40, 50, 60, 70, 80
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
