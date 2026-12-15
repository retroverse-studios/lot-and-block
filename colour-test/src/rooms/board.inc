; Board: one block of the town, 10 lots by 8, each a picture of playfield
; blocks. The stick moves a cursor from lot to lot. Fire uses the chosen
; tool on the lot. Fire held with left or right, or SELECT, chooses the
; tool. RESET lays the sample town out again.
; The picture is made of 12 strips of bytes in cartridge RAM that
; ColKernel, in the fixed slice, reads line by line. BoardDraw writes one
; lot's share of them.

B_SEED_TICKS    = 12            ; laying out 10 lots
B_DRAW_TICKS    = 46            ; drawing one lot

; Called once when the room is entered. The picture is already clear.
        SUBROUTINE
BoardInit
        lda #0
        sta SEEDN
        sta QN
        sta SND
        sta DP
        sta TOOL
        sta hudy
        lda #$80
        sta FMOVED
        lda #4                  ; the cursor starts in the middle
        sta CX
        lda #3
        sta CY
        lda #1
        sta RPT
        sta BLINK
        rts

; Called twice a frame. A = 0 the first time: read the controls then.
        SUBROUTINE
BoardWork
        cmp #0
        bne .units
        jsr BoardColours
        jsr BoardInput
        jsr BoardTick
        jsr BoardCursor
.units  lda SEEDN               ; first the sample town, 10 lots a unit
        cmp #NLOTS
        bcs .draw
        TIME_LEFT B_SEED_TICKS
        bcc .out
        jsr BoardSeed
        jmp .units
.draw   lda QN                  ; lots that changed come first
        beq .full
        TIME_LEFT B_DRAW_TICKS
        bcc .out
        dec QN
        ldx QN
        lda Q,x
        jsr BoardDraw
        jmp .draw
.full   lda DP                  ; then the whole board, if it is being drawn
        cmp #NLOTS
        bcs .out
        TIME_LEFT B_DRAW_TICKS
        bcc .out
        lda DP
        jsr BoardDraw
        inc DP
        jmp .draw
.out    rts

        SUBROUTINE
BoardSeed
        lda #10
        sta TMP
.l      ldx SEEDN
        lda Sample,x
        jsr BoardWr
        inc SEEDN
        dec TMP
        bne .l
        rts

        SUBROUTINE
BoardColours
        inc FR
        lda #0
        sta COLUBK
        rts

; BoardCursor: the cursor, player 0, to its column, and its row for the
; display routine. It blinks. Three lines of the time the picture is off.
        SUBROUTINE
BoardCursor
        lda #$80
        sta curprev
        lda BLINK
        and #$10
        bne .place
        lda CY                  ; times 7, less 7
        asl
        asl
        asl
        sec
        sbc CY
        sec
        sbc #7
        sta curprev
.place  lda CX
        asl
        asl
        asl
        asl
        sec                     ; PosObject draws a wide player a clock to the right,
        sbc #1                  ; and the left edge is the far end of the line before
        bcs .pos
        lda #159
.pos    ldx #0
        jsr PosObject
        sta WSYNC
        sta HMOVE
        jsr Return              ; the HM registers are left alone for 24 cycles
        jsr Return
        sta HMCLR
        rts

; The cursor blinks, and a sound ends.
        SUBROUTINE
BoardTick
        inc BLINK
        lda SND
        beq .out
        dec SND
        bne .out
        lda #0
        sta AUDV0
.out    rts

; BoardCur: X and A = the cursor's lot, CY times 10 and CX.
        SUBROUTINE
BoardCur
        lda CY
        asl
        sta TMP                 ; CY times 2
        asl
        asl                     ; times 8
        clc
        adc TMP
        adc CX
        tax
        rts

; BoardQueue: draw lot A again soon. More than the queue holds are let go.
        SUBROUTINE
BoardQueue
        ldx QN
        cpx #Q_SIZE
        bcs .no
        sta Q,x
        inc QN
.no     rts

; The controls.
        SUBROUTINE
BoardInput
        lda SEEDN
        cmp #NLOTS
        bcs .go
.done   rts
.go     lda btnNew
        and #$01                ; RESET: the sample town again
        beq .noreset
        lda #ROOM_BOARD
        sta nextroom
        rts
.noreset
        lda btnNew
        and #$02                ; SELECT: the next tool
        beq .nosel
        jmp BoardNextTool
.nosel  lda btnNew              ; fire goes down: nothing chosen yet
        bpl .held
        lda #0
        sta FMOVED
.held   bit btn
        bpl .up
        lda joyNew              ; fire held: left and right choose the tool
        bpl .hl
        jmp BoardNextTool
.hl     and #$40
        beq .done
        jmp BoardPrevTool
.up     lda FMOVED              ; fire let go with no tool chosen: use the tool
        bmi .stick
        lda #$80
        sta FMOVED
        lda FR                  ; (not at the very start, before fire was ever down)
        beq .stick
        jmp BoardUse
.stick  lda joy
        bne .push
        lda #1                  ; nothing pushed
        sta RPT
        rts
.push   lda joyNew
        bne .first
        dec RPT                 ; held: move again after a wait
        bne .done
        lda #6
        bne .move
.first  lda #16
.move   sta RPT
        lda joy
        bpl .nr                 ; bit 7: right
        lda CX
        cmp #9
        bcs .nr
        inc CX
.nr     bit joy
        bvc .nl                 ; bit 6: left
        lda CX
        beq .nl
        dec CX
.nl     lda joy
        and #$20                ; down
        beq .nd
        lda CY
        cmp #7
        bcs .nd
        inc CY
.nd     lda joy
        and #$10                ; up
        beq .nu
        lda CY
        beq .nu
        dec CY
.nu     lda #0                  ; show the cursor at once where it lands
        sta BLINK
        rts

        SUBROUTINE
BoardNextTool
        ldx TOOL
        inx
        cpx #NTOOLS
        bcc BoardTool
        ldx #0
        beq BoardTool
BoardPrevTool
        ldx TOOL
        dex
        bpl BoardTool
        ldx #NTOOLS-1
BoardTool
        stx TOOL
        txa                     ; times 8
        asl
        asl
        asl
        sta hudy
        lda #$40                ; fire will not use the tool when it is let go
        sta FMOVED
        lda #4
        sta AUDC0
        lda #12
        sta AUDF0
        lda #3
        jmp BoardSound

; BoardUse: the chosen tool on the cursor's lot. Not on water. A house,
; shop or works lot of the tool's own kind grows a size, to look at each.
        SUBROUTINE
BoardUse
        jsr BoardCur
        jsr BoardRd
        sta SV
        and #$0F
        cmp #2                  ; water
        beq BoardNo
        ldy TOOL
        lda ToolKind,y
        bmi BoardNo             ; the office: there is none here
        ldy TOOL
        cmp #K_HOUSE
        bcc .set
        cmp #K_WORKS+1
        bcs .set
        sta TMP
        lda SV
        and #$0F
        cmp TMP
        bne .new
        lda SV                  ; the same kind: the next size, and after 3 marked out again
        clc
        adc #$10
        and #$3F
        bne .set
.new    lda TMP
.set    jsr BoardWr             ; X is still the lot
        txa
        sta PP
        jsr BoardQueue
        lda PP                  ; and the four beside it: a road may join them
        cmp #10
        bcc .s
        sbc #10
        jsr BoardQueue
.s      lda PP
        cmp #70
        bcs .w
        adc #10
        jsr BoardQueue
.w      lda CX
        beq .e
        ldx PP
        dex
        txa
        jsr BoardQueue
.e      lda CX
        cmp #9
        bcs .tap
        ldx PP
        inx
        txa
        jsr BoardQueue
.tap    lda #8
        sta AUDC0
        lda #10
        sta AUDF0
        lda #4
        bne BoardSound
BoardNo lda #6                  ; a low note: not here
        sta AUDC0
        lda #24
        sta AUDF0
        lda #10
BoardSound
        sta SND
        lda #6
        sta AUDV0
        rts

; ISROAD: Z set if lot X is a road.
        MAC ISROAD
        jsr BoardRd
        and #$0F
        cmp #K_ROAD
        ENDM

; BoardDraw: write lot A's share of the lines.
        SUBROUTINE
BoardDraw
        sta PP
        tax
        jsr BoardRd
        sta SV
        lda PP                  ; the lot's column and row: PP over 10
        ldy #0
        sec
.div    cmp #10
        bcc .place
        sbc #10
        iny
        bne .div
.place  sta PC
        sty TMP                 ; the row times 7
        tya
        asl
        asl
        asl
        sec
        sbc TMP
        sta prow
        ldx PC
        lda ColReg,x
        sta preg
        lda ColRev,x
        sta FREV
        lda ColHigh,x
        sta FHIGH
        lda ColKeep,x
        sta pkeep
        lda SV                  ; the picture: by the kind,
        and #$0F
        tax
        lda KindBase,x
        sta GI
        cpx #K_ROAD
        beq .road
        cpx #K_HOUSE
        bcc .tile
        cpx #K_WORKS+1
        bcs .tile
        lda SV                  ; and a house's, shop's or works' size,
        lsr
        lsr
        lsr
        lsr
        and #3
        bpl .add
.road   lda #0                  ; and a road's neighbours: west 8, south 4, east 2, north 1
        sta RM
        lda PC
        beq .rs
        ldx PP
        dex
        ISROAD
        bne .rs
        lda #8
        sta RM
.rs     lda PP
        cmp #70
        bcs .re
        adc #10
        tax
        ISROAD
        bne .re
        lda RM
        ora #4
        sta RM
.re     lda PC
        cmp #9
        bcs .rn
        ldx PP
        inx
        ISROAD
        bne .rn
        lda RM
        ora #2
        sta RM
.rn     lda PP
        cmp #10
        bcc .rd
        sbc #10
        tax
        ISROAD
        bne .rd
        inc RM
.rd     lda RM
.add    clc
        adc GI
        sta GI
.tile   lda #0                  ; its eight bytes: Tiles + the picture times 8
        sta rp+1
        lda GI
        asl
        asl
        rol rp+1
        asl
        rol rp+1
        clc
        adc #<Tiles
        sta rp
        lda rp+1
        adc #>Tiles
        sta rp+1
        ldy #7
        lda (rp),y
        sta FAM
        dey
.g      lda (rp),y
        jsr BoardPlace
        sta PG,y
        dey
        bpl .g
        ldx #13                 ; the seven rows, on each turn of lines that lights them
.f      lda FamBit,x
        and FAM
        beq .dark
        ldy Mod7,x
        lda PG,y
.dark   sta pbuf,x
        dex
        bpl .f
        jmp PutLot

; BoardPlace: four blocks in A, bit 0 the left one, to where this lot's
; column keeps them in its playfield byte. Keeps X and Y.
        SUBROUTINE
BoardPlace
        bit FREV
        bpl .high
        stx TMPX
        tax
        lda Rev4,x
        ldx TMPX
.high   bit FHIGH
        bpl .out
        asl
        asl
        asl
        asl
.out    rts
