; Cars: up to four dots that drive the roads of the block shown. They are
; for show: no rule reads them. A road is two kerb lines with two dark lanes
; between them, and a car is one lit dot in a lane. Cars keep left: north
; in the west lane, south in the east, east in the north, west in the south.
;
; One car moves one dot each frame, so each car moves every fourth frame.
; In a town so big that the rules use every frame, a car is sure of its
; move only every other frame, and takes the rest as time allows.
; At the middle of a lot it may turn: left at the first of the two middle
; dots, right at the second. It goes only where there is road. With no road
; ahead or beside, turning right twice brings it back the way it came.
; A car that drives off the block, or whose road has gone, is taken away,
; and a new one starts on a road lot chosen by chance. The more people the
; town has, the more cars: CarPop.
;
; A car's two kept numbers: x + 1 (0: no car), and y with its heading in
; the top two bits: 0 north, 1 east, 2 south, 3 west. They are dots of the
; block shown, so a car in another block's place is checked against this
; block's roads like any other. The cursor's lot hides a car: the frame
; there is drawn again every few frames.
NCARS   = 4
CARX    = DIG                   ; this step's car: nothing else uses DIG between its own steps
CARY    = DIG+1
CARDIR  = DIG+2
CARI    = DIG+3                 ; which kept numbers are its

        SUBROUTINE
CarStep lda TD
        and #$7F
        sta TD
        ldx #S_CARN             ; the next car's turn
        jsr StatRd
        clc
        adc #1
        and #3
        jsr StatWr
        asl
        adc #S_CAR              ; carry is clear
        sta CARI
        tax
        jsr StatRd
        cmp #0
        bne .live
        jmp CarSpawn
CarKill lda #0                  ; no car
        ldx CARI
        jmp StatWr
.live   sta CARX
        dec CARX
        inx
        jsr StatRd
        sta CARY
        asl
        rol
        rol
        and #3
        sta CARDIR
        lda CARY
        and #$3F
        sta CARY
        jsr CarLot              ; is its lot still a road? If not, the lot has been drawn again
        cmp #K_ROAD
        bne CarKill
        lda CARDIR              ; how far along the lot it is
        lsr
        lda CARY
        bcc .al
        lda CARX
.al     and #7
        sta tlen                ; (no text is being drawn)
        tax                     ; where a lane leaves the lot the dot is the kerb's now, if the
        lda CarEnd,x            ; road next to it has gone: leave it lit
        bmi .open
        bcc .ns
        eor #3                  ; east and west, not north and south
.ns     jsr CarWay
        bne CarKill
.open   jsr CarHid
        beq .turn
        ldx CARX
        ldy CARY
        jsr Unplot
.turn   lda tlen
        ldx CARDIR
        cmp CarFirst,x
        beq .first
        cmp CarSecond,x
        bne .move
        txa                     ; the second middle dot: straight on if there is road
        jsr CarWay              ; ahead, and none to the right or chance says so
        bne .right
        ldx CARDIR
        inx
        txa
        jsr CarWay
        bne .move
        jsr CarRnd
        bcc .move
.right  inc CARDIR
        bne .move
.first  dex                     ; the first: left, if there is road, and chance says
        txa                     ; so or there is no other way
        jsr CarWay
        bne .move
        jsr CarRnd
        bcs .left
        lda CARDIR
        jsr CarWay
        beq .move
        ldx CARDIR
        inx
        txa
        jsr CarWay
        beq .move
.left   dec CARDIR
.move   lda CARDIR
        and #3
        sta CARDIR
        tax
        clc
        lda CARX
        adc CarDX,x
        sta CARX
        cmp #96
        bcs .dead               ; off the block
        clc
        lda CARY
        adc CarDY,x
        sta CARY
        cmp #64
        bcs .dead
        txa                     ; at a lot's edge: is the lot a road? One may have gone
        lsr                     ; since the car chose its way
        lda CARY
        bcc .al2
        lda CARX
.al2    and #7
        beq .chk
        cmp #7
        bne CarShow
.chk    jsr CarLot
        cmp #K_ROAD
        beq CarShow
.dead   jmp CarKill
CarShow jsr CarHid
        beq .store
        ldx CARX
        ldy CARY
        jsr Plot
.store  ldx CARI
        ldy CARX
        iny
        tya
        jsr StatWr
        inx
        lda CARDIR
        lsr
        ror
        ror
        ora CARY
        jmp StatWr

; A new car: a lot of the block by chance, taken if it is a road with a
; road ahead of the way the car would face.
CarSpawn
        lda CARI
        sec
        sbc #S_CAR
        lsr
        tax
        lda POP+1
        bne .any
        lda POP
        cmp CarPop,x
        bcc .no
.any    jsr CarRnd
        sta CARY
        and #$0F
        cmp #12
        bcs .no
        asl
        asl
        asl
        sta CARX
        lda CARY
        lsr
        and #$38
        sta CARY
        jsr CarLot
        cmp #K_ROAD
        bne .no
        lda frame
        lsr
        lsr
        and #3
        sta CARDIR
        jsr CarWay
        bne .no
        ldx CARDIR
        lda CARX
        ora CarSX,x
        sta CARX
        lda CARY
        ora CarFirst,x
        sta CARY
        jmp CarShow
.no     rts

; CarLot: A = the lot the car is on, with WX, WY its place in the world.
        SUBROUTINE
CarLot  lda CARX
        lsr
        lsr
        lsr
        ldx BX
        clc
        adc CarMul12,x
        sta WX
        lda BY
        asl
        asl
        asl
        sta WY
        lda CARY
        lsr
        lsr
        lsr
        clc
        adc WY
        sta WY
        jmp SimGet

CarEnd  .byte $FF, $FF, 0, $FF, $FF, 2, $FF, $FF        ; which way out of the lot is next to a dot, for one going north or south

; CarHid: Z set if the car is on the cursor's lot.
CarHid  lda CARX
        lsr
        lsr
        lsr
        cmp CX
        bne .x
        lda CARY
        lsr
        lsr
        lsr
        cmp CY
.x      rts

; CarWay: Z set if the lot next to WX, WY towards heading A is a road.
; WX and WY are left as they were.
CarWay  and #3
        tax
        stx t0
        clc
        lda WX
        adc CarDX,x
        sta WX
        clc
        lda WY
        adc CarDY,x
        sta WY
        jsr SimGet
        tay
        ldx t0
        sec
        lda WX
        sbc CarDX,x
        sta WX
        sec
        lda WY
        sbc CarDY,x
        sta WY
        cpy #K_ROAD
        rts

; CarRnd: A = chance, and carry a bit of it. The cars have their own, so
; the rules' chance is as it would be without them.
CarRnd  ldx #S_CRND
        jsr StatRd
        cmp #0
        bne .go
        lda #$A5
.go     lsr
        bcc .n
        eor #$B8
.n      jmp StatWr

CarMul12
        .byte 0, 12, 24, 36, 48, 60, 72, 84
CarDX   .byte 0, 1, 0, $FF
CarDY   .byte $FF, 0, 1, 0
CarFirst                        ; how far along a lot the first middle dot is, by heading:
        .byte 4, 3, 3, 4        ; and where across the lot a new car starts, top to bottom
CarSecond
        .byte 3, 4, 4, 3
CarSX   .byte 3, 3, 4, 4        ; and left to right
CarPop  .byte 1, RANK_VILLAGE, RANK_TOWN, RANK_CITY     ; the people a town needs for each car: one more at each rank
