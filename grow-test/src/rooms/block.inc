; Block: one block of the town, 12 lots by 8, each an 8 by 8 picture.
; When nothing needs drawing, the time left in each frame goes to the rules
; (sim.inc), which work the town out a lot at a time.
; The stick moves a cursor from lot to lot, and off an edge to the next
; block. Fire builds with the tool chosen. Fire held with left or right, or
; SELECT, chooses the tool. RESET, held for two seconds, goes back to the
; title screen, as the office's NEW TOWN line does.
; The OFFICE tool opens the town office (card.inc): the rate of tax, the
; report card and the survey map, which is the whole world, a dot a lot.
; The town waits while any of them is up.
; A second stick, in the right port, is a short way to the same things: left
; and right choose the tool, up opens the office and fire the survey map. It
; is never needed. A port with nothing in it reads as a stick nobody pushes.

B_DRAW_TICKS    = 19            ; drawing one lot: 16.4 ticks at most, measured by run_rom.py, and 2 to spare
B_STEP_TICKS    = 27            ; one step of the rules (with 25 a full world ran frames long, so do not trim it): about 19 ticks at most (17.4 measured, and 1.7 for what serves the block),
                                ; and 3 more at the end of a row of blocks, when what the services serve is turned over
B_FLOOD_TICKS   = 33            ; and in the month of a big flood, when a building looks two lots off: about 6 more (at 22 a frame ran long)
B_SIM_TICKS     = 40            ; the month's sums and the year's, a step of their own after the world's last lot: 34.3 ticks at most, measured
                                ; over 7,000 month ends (with the last lot in the same step a frame in about 100 months ran long)
B_TEXT_TICKS    = TEXT_TICKS+10 ; half a line of text made of several pieces
B_CARD_TICKS    = 29            ; a piece of the report card: 26.3 ticks at most, measured the same way
B_SVC_TICKS     = 29            ; a service's step, from where the rules know the lot is one: 28.2 ticks in all for a hospital that
                                ; changes rank and serves all eight rows of blocks, and 2.4 of them are behind it by then
B_YEAR_TICKS    = 40            ; keeping a year's numbers: 32 ticks at most, measured
B_CAR_TICKS     = 21            ; a car's move: 17.6 ticks at most, measured in the test

; Called once when the room is entered. The picture is already clear.
        SUBROUTINE
BlockInit
        ldx #S_HOLD             ; RESET is not held yet, NEW TOWN says NO, and no year is kept
        ldy #S_CHFIN+1
        jsr StatZero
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
        sta J1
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
        jsr BlockColours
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
        ldx #S_HOLD             ; RESET held for two seconds: the title screen. One
        lda btn                 ; touch must not lose a town
        lsr
        bcs .reset
        lda #0
        jsr StatWr
        bne .on                 ; always: Y is the slice, and the last thing loaded
.reset  jsr StatInc
        jsr StatRd
        cmp #RESET_HOLD
        bcc .on
        lda #ROOM_TITLE
        sta nextroom
        rts
.on     jsr BlockStick2
        lda CARD
        beq .play
        ldx #0                  ; the report card or the survey map is up: the town waits,
        cmp #FIN_FIRST          ; and the stick is read in the office's slice (office.inc), or
        lda #SL_OFFICE          ; the next one's for the final grade and the charts (years.inc)
        adc #0
        jsr FarCall
        bcc .units
        jsr BlockFlip           ; carry: back to the town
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
.office cmp #OFFICE_SHOWN       ; the town office the same way, from its own slice
        beq .done
        TIME_LEFT B_CARD_TICKS
        bcc .done
        ldx #1
        lda #SL_OFFICE
        jsr FarCall
        jmp .units
.map    cmp #FIN_FIRST
        bcc .survey
        cmp #FIN_SHOWN          ; the final grade's screen is the office's too
        beq .done
        cmp #CH_SHOWN
        beq .done
        TIME_LEFT B_CARD_TICKS
        bcc .done
        ldx #1
        lda CARD                ; and the charts the slice's after it
        cmp #CH_FIRST
        lda #SL_OFFICE
        adc #0
        jsr FarCall
        jmp .units
.survey cmp #MAP_SHOWN          ; the survey map the same way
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
        bcs .dxend
        jmp .units
.dxend  lda #0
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
        bcs .year               ; and the town is not bankrupt
        lda SWX                 ; a new month waits for the last to be long enough
        ora SWY
        bne .going
.year   ; first, a year that has just ended is kept (years.inc)
        TIME_LEFT B_YEAR_TICKS
        bcc .out
        ldx #2
        lda #SL_YEARS
        jsr FarCall
        bcs .bust               ; bankrupt: no further
        lda MCLK
        cmp SPEED
        bcc .out
        lda #0
        sta MCLK
.going  lda SWY                 ; after the world's last lot come the month's sums
        cmp #WORLD_H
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
.step   lda SWX                 ; as a year starts, is a picture of the town due? (.snapq)
        ora SWY
        ora MON
        beq .snapq
.rule   lda #SL_SIM
        jsr FarCall
        lda TD
        asl
        bne .out
        jmp .rules
.out    bit TD                  ; the time left over: a car's move, if one waits
        bpl .nocar
        jmp .car
.nocar  rts
.bust   lda MSG                 ; the news stays a while, and then comes the end (years.inc)
        bne .out
        lda #END_FIRST
        jmp BlockOpen
; As years 5 and 15 start a picture of the town is taken, for the final
; grade's screen: the town waits about a second. (It is asked at a step, in
; the step's own time: asked before the time was looked at, a city's year end
; ran a line long.)
.snapq  lda YEAR
        cmp #SNAP_Y1
        beq .snap
        cmp #SNAP_Y2
        bne .rule
.snap   ldx #2
        lda #SL_OFFICE
        jsr FarCall
        bcc .rule
        lda #255                ; the month's wait is over, and stays so
        sta MCLK
        bne .out

; The picture's colour, every frame, since the text has changed it. What it
; is, and what the lines of text have, is worked out every 8 frames.
        SUBROUTINE
BlockSwitches
        lda frame
        and #7
        bne .pict
        jsr BlockColours
.pict   ldx #S_PCOL
        jsr StatRd
        sta COLUP0
        sta COLUP1
        rts
BlockColours
        ldx #3
        lda #SL_YEARS
        jmp FarCall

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
.snd    lda MSG                 ; the year's news goes after a while
        beq .nomsg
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
        lsr                     ; RESET touched: say that it wants holding
        bcc .noreset
        lda #NO_RESET
        jmp BlockSay
.noreset
        lda btnNew
        and #$02                ; SELECT: the next tool
        beq .nosel
        jsr BlockNextTool
.nosel  lda btnNew
        bpl .nofire
        lda #1                  ; fire goes down
        sta FDOWN
.nofire lda FDOWN
        beq .stick
        lda btn
        bmi .held
        lda FDOWN               ; fire let go: build, unless it chose a tool
        ldx #0
        stx FDOWN
        cmp #2
        bcs .done
        jmp BlockBuild
.held   lda joyNew              ; fire held: left and right choose the tool
        bpl .hl
        jsr BlockNextTool
        lda #2
        sta FDOWN
.hl     bit joyNew
        bvc .done
        jsr BlockPrevTool
        lda #2
        sta FDOWN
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

; The second stick, read every frame so that a push counts once. While the
; block is up, left and right choose the tool, up opens the town office and
; fire the survey map. While the office, the card or the map is up, its fire
; is fire.
        SUBROUTINE
BlockStick2
        lda SWCHA               ; the right port's stick, 0 = pushed
        eor #$FF
        and #$0F
        bit INPT5               ; and its fire, bit 7 0 = pressed
        bmi .nf
        ora #$80
.nf     tay
        lda J1
        eor #$FF
        sty J1
        and J1                  ; pushed this frame and not last
        beq .out
        ldx CARD
        beq .play
        and #$80
        ora btnNew
        sta btnNew
.out    rts
.play   tax
        and #$08                ; right: the next tool
        beq .nr
        jsr BlockNextTool
.nr     txa
        and #$04                ; left: the tool before
        beq .nl
        jsr BlockPrevTool
.nl     txa
        and #$01                ; up: the town office
        beq .nu
        lda #OFFICE_FIRST
        bne BlockOpen
.nu     txa
        bpl .out                ; fire: the survey map, as the office's map line opens it
        lda #0
        sta DY
        lda #MAP_FIRST
; BlockOpen: the office or the map, A its first piece. The town waits.
BlockOpen
        sta CARD
        lda #0
        sta QN
        sta DX                  ; the office's mark on its first line
        sta SND
        sta AUDV0
        sta FDOWN               ; a fire held on the first stick builds nothing after
        rts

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
        jmp BlockOpen
.tool   lda DEBT
        cmp #2
        bcs .low
        ldx CX                  ; what is there now? A press must never take a
        ldy CY                  ; building away, unless the tool is CLEAR
        jsr BlockAt
        sta WX
        and #$0F
        tay
        lda #NO_WATER
        cpy #K_WATER
        beq .no
        ldx TOOL
        lda ToolKind,x
        bne .build
        lda #NO_BARE            ; CLEAR, on grass
        cpy #0
        beq .no
        bne .pay
.build  lda #NO_SAME
        sty WY
        ldy ToolKind,x
        cpy WY
        beq .no
        ldy WY
        cpy #K_WATER            ; grass and woods can be built on,
        bcc .pay
        lda #NO_FULL            ; and a marked lot with nothing on it yet
        cpy #K_HOUSE
        bcc .no
        cpy #K_WORKS+1
        bcs .no
        lda WX
        and #$70
        beq .pay
        lda #NO_FULL
        bne .no
.pay    sec                     ; can the town pay?
        lda FUNDS
        sbc CostLo,x
        tay
        lda FUNDS+1
        sbc CostHi,x
        bcs .paid
        lda #NO_MONEY
.no     jsr BlockSay
.low    lda #6                  ; a low note: not here, or not now
        sta AUDC0
        lda #24
        sta AUDF0
        lda #10
        bne .sound
.paid   sta FUNDS+1
        sty FUNDS
        lda ToolKind,x
        jsr LotWr
        ldx CX                  ; the lot, and its neighbours: a road joins up.
        ldy CY                  ; (BlockQueue keeps Y)
        jsr BlockQueue
        ldx CX
        inx
        jsr BlockQueue
        ldx CX
        dex
        jsr BlockQueue
        ldx CX
        iny
        jsr BlockQueue
        ldx CX
        dey
        dey
        jsr BlockQueue
        lda TD
        ora #$06                ; the funds, and the lot's name
        sta TD
        lda #8                  ; a tap
        sta AUDC0
        lda #10
        sta AUDF0
        lda #4
.sound  sta SND
        lda #6
        sta AUDV0
        rts

; BlockSay: A is why a press did nothing, for a second and a half in the
; news' place. The town's own news is not covered: only an older reason is.
        SUBROUTINE
BlockSay
        sta WX
        ldx #S_NEWS
        lda MSG
        beq .say
        jsr StatRd
        tay
        bmi .out                ; a robbery
        cmp #NEWS_NO
        bcc .out
.say    lda WX
        jsr StatWr
        lda #NO_FRAMES
        sta MSG
        lda TD
        ora #$14
        sta TD
.out    rts

; BlockAt: A = the kind of the lot at X, Y of the block shown, with lp on
; it and WX, WY its place in the world.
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
        jmp SimGet              ; in the fixed slice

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
        jsr SimGet
        cmp #K_ROAD
        bne .e
        inc MASK
.e      inc WY
        inc WX                  ; east
        jsr SimGet
        cmp #K_ROAD
        bne .s
        lda MASK
        ora #2
        sta MASK
.s      dec WX
        inc WY                  ; south
        jsr SimGet
        cmp #K_ROAD
        bne .w
        lda MASK
        ora #4
        sta MASK
.w      dec WY
        dec WX                  ; west
        jsr SimGet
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
