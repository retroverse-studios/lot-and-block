; Block: one block of the town, 12 lots by 8, each an 8 by 8 picture.
; When nothing needs drawing, the time left in each frame goes to the rules
; (sim.inc), which work the town out a lot at a time.
; The stick moves a cursor from lot to lot, and off an edge to the next
; block. Fire builds with the tool chosen. Fire held with left or right, or
; SELECT, chooses the tool. RESET goes back to the title screen.
; The OFFICE tool opens the town office (card.inc): the rate of tax, the
; report card and the survey map, which is the whole world, a dot a lot.
; The town waits while any of them is up.

B_DRAW_TICKS    = 19            ; drawing one lot: 16.4 ticks at most, measured by run_rom.py, and 2 to spare
B_STEP_TICKS    = 27            ; one step of the rules: about 19 ticks at most (17.4 measured, and 1.7 for what serves the block),
                                ; and 3 more at the end of a row of blocks, when what the services serve is turned over
B_FLOOD_TICKS   = 33            ; and in the month of a big flood, when a building looks two lots off: about 6 more (at 22 a frame ran long)
B_SIM_TICKS     = 52            ; and the world's last lot, with the month's sums and the year's: 49.4 ticks at a city's year end, measured
                                ; (at 44 that frame ran 5 lines long)
                                ; (the step grew by 2 with a service's look at its neighbours: at 25 a frame ran a line long)
B_TEXT_TICKS    = TEXT_TICKS+10 ; half a line of text made of several pieces
B_CARD_TICKS    = 29            ; a piece of the report card: 26.3 ticks at most, measured the same way
B_SVC_TICKS     = 29            ; a service's step, from where the rules know the lot is one: 28.2 ticks in all for a hospital that
                                ; changes rank and serves all eight rows of blocks, and 2.4 of them are behind it by then
B_CAR_TICKS     = 21            ; a car's move: 17.6 ticks at most, measured in the test
B_SPEED         = 120           ; a month is two seconds, or as long as a pass over the world takes

; Called once when the room is entered. The picture is already clear.
        SUBROUTINE
BlockInit
        lda #START_BX
        sta BX
        lda #START_BY
        sta BY
        lda #1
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
        lda #255                ; the first month starts at once
        sta MCLK
        ldx #S_LEVEL            ; the level says how much money the town starts with
        jsr StatRd
        tax
        lda LevelLo,x
        sta FUNDS
        lda LevelHi,x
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
        lda MCLK                ; the month's clock, to 255
        cmp #255
        beq .late
        inc MCLK
.late   jsr BlockSwitches
        lda CARD
        beq .play
        jsr CardInput           ; the report card or the survey map is up: the town waits
        jmp .units
.play   jsr BlockInput
        jsr BlockTick
.units  lda CARD
        beq .lots
        bmi .map
        cmp #OFFICE_FIRST
        bcs .office
        cmp #CARD_PIECES+1      ; the card, a piece a unit, until it is all drawn
        bcs .done
        bcc .piece
.office cmp #OFFICE_SHOWN       ; the town office the same way
        beq .done
        bne .piece
.map    cmp #MAP_SHOWN          ; the survey map the same way
        beq .done
.piece
        TIME_LEFT B_CARD_TICKS
        bcc .done
        lda #SL_CARD
        jsr FarCall
        jmp .units
.done   rts
.lots   lda QN                  ; lots that changed come first
        beq .full
        TIME_LEFT B_DRAW_TICKS
        bcc .done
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
        bcs .draw
        rts
.draw   ldx DX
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
        asl                     ; (bit 7 is a car's move, not text)
        beq .sim
        TIME_LEFT B_TEXT_TICKS
        bcc .ret
        lda #SL_TEXT
.far    jsr FarCall
        jmp .text
.car    TIME_LEFT B_CAR_TICKS
        bcc .ret
        lda #SL_SIM2            ; the cars are with the sums
        bne .far
.ret    rts
.sim    bit TD                  ; a car moves in the time the rules leave. In a big
        bpl .rules              ; town they leave little, so on every other frame
        lda frame               ; the car goes first
        lsr
        bcc .car
.rules  lda QN                  ; and what is left goes to the rules, a lot a unit,
        bne .out                ; while nothing waits to be drawn,
        lda DEBT
        cmp #2
        bcs .out                ; and the town is not bankrupt
        lda SWX                 ; a new month waits for the last to be long enough
        ora SWY
        bne .going
        lda MCLK
        cmp SPEED
        bcc .out
        lda #0
        sta MCLK
.going  lda SWY                 ; the world's last lot does the month's sums
        cmp #WORLD_H-1
        bne .quick
        lda SWX
        cmp #WORLD_W-1
        bne .quick
        TIME_LEFT B_SIM_TICKS
        bcc .out
        bcs .step
.quick  lda FLD                 ; a step is longer in the month of a big flood
        cmp #2
        bne .usual
        lda MON
        cmp #FLOOD_MON
        bne .usual
        TIME_LEFT B_FLOOD_TICKS
        bcc .out
        bcs .step
.usual  TIME_LEFT B_STEP_TICKS
        bcc .out
.step
        lda #SL_SIM
        jsr FarCall
        lda TD
        asl
        beq .rules
.out    bit TD                  ; the time left over: a car's move, if one waits
        bmi .car
        rts

; The TV type switch: colour is lamp yellow on black, black and white is
; the kit's green.
        SUBROUTINE
BlockSwitches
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
        lda TD                  ; a car moves each frame
        ora #$80
        sta TD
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
        beq .gone
        lda MSG                 ; every 8 frames, the news' tune's next note
        and #7
        cmp #7
        bne .nomsg
        lda TD
        ora #$40
        bne .td
.gone   lda TD
        ora #$04                ; the lot's name back
.td     sta TD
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
        and #$01                ; RESET: back to the title screen
        beq .noreset
        lda #ROOM_TITLE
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
        cmp #NBX-1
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
        cmp #NBY-1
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

; The controls while the town office, the report card or the survey map is
; up. RESET starts again. In the office the stick chooses a line and, on
; the tax line, the rate; fire opens the line. On the card, fire puts the
; block back. On the map, once it is
; drawn, the stick moves the block's mark from block to block and fire goes
; to the block marked.
        SUBROUTINE
CardInput
        lda #0                  ; no tune while the town waits
        sta AUDV1
        lda btnNew
        and #$01
        beq .noreset
        lda #ROOM_TITLE
        sta nextroom
        rts
.noreset
        lda CARD
        bmi .map
        cmp #OFFICE_FIRST
        bcs .office
        lda btnNew
        bpl .stay
.back   lda #0
        sta CARD
        jmp BlockFlip
.stay   rts
.office cmp #OFFICE_SHOWN       ; the town office, once it is drawn: DX is the line marked
        bne .stay
        lda btnNew
        bpl .ostick
        ldx DX                  ; fire: the tax line does nothing,
        beq .stay
        cpx #3
        bcs .back               ; the last goes back to the town,
        lda #0
        sta DX
        sta DY
        lda #1                  ; and between them the report card
        cpx #1
        beq .open
        lda #MAP_FIRST          ; and the survey map
.open   sta CARD
        rts
.ostick lda joyNew
        beq .stay
        and #$20                ; down and up move the mark
        beq .oup
        lda DX
        cmp #3
        bcs .oup
        inc DX
.oup    lda joyNew
        and #$10
        beq .otax
        lda DX
        beq .otax
        dec DX
.otax   lda DX                  ; on the tax line, right and left move the rate,
        bne .odraw
        lda DEBT                ; unless the town is bankrupt
        cmp #2
        bcs .odraw
        lda joyNew
        bpl .oleft
        lda RATE
        cmp #9
        bcs .oleft
        inc RATE
.oleft  bit joyNew
        bvc .odraw
        lda RATE
        beq .odraw
        dec RATE
.odraw  lda #OFFICE_DYN         ; the marks and the rate again
        sta CARD
        rts
.map    cmp #MAP_SHOWN
        bne .stay
        lda btnNew
        bmi .back
        inc BLINK               ; the mark blinks: it is on while bit 4 is 0
        lda BLINK
        and #$0F
        bne .stick
        jsr MapMark
.stick  lda joyNew
        beq .stay
        lda BLINK
        and #$10
        bne .off
        jsr MapMark             ; off, where it was
.off    lda joyNew
        bpl .nr
        lda BX
        cmp #NBX-1
        bcs .nr
        inc BX
.nr     bit joyNew
        bvc .nl
        lda BX
        beq .nl
        dec BX
.nl     lda joyNew
        and #$20
        beq .nd
        lda BY
        cmp #NBY-1
        bcs .nd
        inc BY
.nd     lda joyNew
        and #$10
        beq .nu
        lda BY
        beq .nu
        dec BY
.nu     jsr MapMark             ; and on, where it is
        lda #1
        sta BLINK
        lda #MAP_NAME           ; the block's name again
        sta CARD
        rts

; MapMark: turn over the 12 by 8 dots of the block BX, BY on the survey map.
; Two blocks are three column strips: an even block has a strip and the
; left half of the next, an odd one the right half of a strip and the next.
        SUBROUTINE
MapMark lda BX
        lsr
        sta WX
        asl
        adc WX                  ; carry is clear: 3 x half the block
        sta WX
        lda BX
        lsr
        bcs .odd
        ldx WX
        lda #$FF
        jsr MapXor
        ldx WX
        inx
        lda #$F0
        jmp MapXor
.odd    ldx WX
        inx
        lda #$0F
        jsr MapXor
        ldx WX
        inx
        inx
        lda #$FF
        jmp MapXor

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

; BlockBuild: use the tool. OFFICE opens the town office, bankrupt or not.
; The rest put their kind of lot under the cursor, if the town can pay, and not
; on water. A bankrupt town builds nothing.
        SUBROUTINE
BlockBuild
        ldx TOOL
        cpx #T_OFFICE
        bne .tool
        lda #OFFICE_FIRST       ; the town office, from its first piece
        sta CARD
        lda #0
        sta QN
        sta DX                  ; the mark on its first line
        sta SND
        sta AUDV0
        rts
.tool   lda DEBT
        cmp #2
        bcc .lot
        jmp .no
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
        tya                     ; the row of blocks is the RAM bank
        lsr
        lsr
        lsr
        clc
        adc #RAM_WORLD
        sta lb
        tya
        and #7
        tay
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
.plain  and #$7F                ; (less a house's view)
        cmp #$40                ; under water
        bcc .dry
        lda #FLOOD_TILE
        bne .tile
.dry    and #$0F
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
        bne .np
        lda #6                  ; a power station is tile 6,
        bne .tile
.np     cmp #K_LEVEE
        bne .svc
        lda #7                  ; a levee 7,
        bne .tile
.svc    ldx #SVC_TILE           ; and a service's pictures follow the zones': three ranks each
        cmp #K_PARK
        beq .rank
        ldx #SVC_TILE+3
        cmp #K_FIRE
        beq .rank
        ldx #SVC_TILE+6
        cmp #K_SCHOOL
        beq .rank
        ldx #SVC_TILE+9
.rank   stx MASK
        lda SLOT
        lsr
        lsr
        lsr
        lsr
        clc
        adc MASK
        bne .zt
.zone   sbc #K_HOUSE-1          ; carry is clear: kind - 4
        asl
        asl
        sta MASK
        lda SLOT
        lsr
        lsr
        lsr
        lsr
        and #3
        ora MASK                ; kind x 4 + size: twelve pictures
.zt     asl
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
        REPEAT 8
        .byte <($F000 + N * WORLD_W)
N       SET N + 1
        REPEND
RowHi
N       SET 0
        REPEAT 8
        .byte >($F000 + N * WORLD_W)
N       SET N + 1
        REPEND
