; The rules: how the town grows. tools/town.py has the same rules in Python
; (class Town), and the test runs the two side by side.
;
; A fire house covers the block it is in. The rules note each one they
; pass (CoverSet), and when a row of blocks is done what was noted becomes
; what counts (CoverTurn), so a fire house counts from the month after it
; is built and stops counting the month after it is cleared.
;
; SimLot looks at the next lot, left to right and top to bottom. A building,
; a power station or a park is one step. Bare land needs nothing and a road
; only counting, so a step goes over a whole run of those: to the next
; thing built, the row's end or SKIP_MAX lots. A pass over the whole world is a month, and SimMonth
; does the month's sums.
; This slice is not the block's, so it has its own copies of the few small
; routines it shares with it.

SKIP_MAX        = 32
        SUBROUTINE
SimLot  ldx SWX
        stx WX
        ldy SWY
        sty WY
        jsr SimGet
        sta SLOT
        and #$0F
        cmp #K_ROAD+1
        bcs .built
        sec                     ; bare land or road: over the run of it, to the row's end
        lda #WORLD_W            ; or SKIP_MAX lots
        sbc SWX
        ldy SWY                 ; the world's last lot gets a step of its own:
        cpy #WORLD_H-1          ; the month's sums come with it, and they are long
        bne .cap
        cmp #2
        bcc .cap
        sbc #1
.cap    cmp #SKIP_MAX+1
        bcc .run
        lda #SKIP_MAX
.run    tax
        jsr LotSkip
        tya
        clc
        adc SWX
        sta SWX
        cmp #WORLD_W
        bcc .ran
        lda #WORLD_W-1          ; the row's end: SimOn takes it from the last lot
        sta SWX
        jmp .next
.ran    rts
.built  cmp #K_POWER
        bne .notpower
        inc CSTN                ; counted to 255 and no further
        bne .tonext
        dec CSTN
        bne .tonext
.notpower
        ldx #0                  ; a service
        cmp #K_PARK
        beq .svc
        inx
        cmp #K_FIRE
        beq .svc
        inx
        cmp #K_SCHOOL
        beq .svc
        inx
        cmp #K_HEALTH
        bne .notsvc
.svc    jmp .service
.notsvc
        cmp #K_WORKS+1
        bcc .ours
.tonext jmp .next
.ours   sbc #K_HOUSE-1          ; carry is clear: kind - 4
        asl
        sta ZK                  ; 0 house, 2 shop, 4 works
        tax
        lda SLOT
        and #$80                ; a house with a view: its lot's top bit,
        sta DIG+3               ; as it will be written,
        sta DIG+2               ; and as it was
        lda SLOT
        lsr
        lsr
        lsr
        lsr
        and #7
        sta LVL
        cmp #4                  ; under water: it counts for nothing, and when the
        bcc .dry                ; water has gone it is a size smaller
        jsr SimFloodOn
        bcs .wet
        lda LVL
        and #3
        beq .d0
        sec
        sbc #1
.d0     sta LVL
        jmp .write
.wet    jmp .next
.dry    clc                     ; count its size
        adc CNT,x
        sta CNT,x
        bcc .counted
        inc CNT+1,x
.counted
        lda DIG+2               ; with a view, its size counts again for tax
        beq .plain
        ldx #S_VAL
        jsr StatRd
        clc
        adc LVL
        jsr StatWr              ; (the carry is kept)
        bcc .vdone
        inx
        jsr StatInc
.vdone  ldx ZK
.plain  txa                     ; a house lot with room to grow: the grade wants to know
        bne .chance
        lda LVL
        cmp #3
        bcs .full
        inc CROOM
        bne .full
        dec CROOM               ; counted to 255 and no further
.full   lda MON                 ; one month a year, its people are counted for each
        cmp #SUBJ_MON           ; service that serves its block: the report card's subjects
        bne .chance
        jsr SimServes
        lda LVL
        jsr ServedAdd
.chance lda RND                 ; one pass in four, by chance
        lsr
        bcc .r
        eor #$B8
.r      sta RND
        cmp #FIRE_R             ; one visit in 255: fire
        bne .nofire
        jmp .fire
.nofire cmp #CRIME_R            ; and as often, a robbery
        bne .nocrime
        jmp .crime
.nocrime
        jsr SimFloodMon         ; in a flood's month every building looks about it,
        bcs .look
        lda RND                 ; in others one in four, by chance
        and #3
        beq .look
        jmp .next
.look   lda MON                 ; what serves its block, unless that is known already
        cmp #SUBJ_MON
        bne .rd
        lda ZK
        beq .have
.rd     jsr SimServes
.have   lda RND                 ; its luck this month, 0 to 7, against the tax
        lsr
        lsr
        and #7
        sta SLOT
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
        lda #0                  ; a view: a house with water, woods or a park beside it
        ldx ZK
        bne .nv
        lda DIRT
        and #$50
        beq .nv
        lda #$80
.nv     sta DIG+3
        jsr SimFloodMon
        bcc .grows
        lda LVL                 ; a flood: a building,
        beq .grows
        lda DIRT
        and #$20                ; with no levee beside it,
        bne .grows
        lda DIRT
        and #$40                ; and water beside it,
        bne .flood
        lda FLD                 ; or in a big flood two lots off,
        cmp #2
        bcc .grows
        jsr SimFar
        bcc .grows
.flood  lda LVL                 ; goes under water
        ora #4
        sta LVL
        jmp .write
.grows  lda RND
        and #3
        beq .g
        jmp .next
.g      lda ACC
        bne .road
        lda LVL                 ; no road: it shrinks
        beq .tonext2
        dec LVL
        jmp .write
.tonext2
        jmp .same
.road   lda RATE                ; at a rate of 8 or 9, now and then people leave,
        cmp #8
        bcc .stay
        jsr SimParked           ; but not a house beside a park
        bcs .stay
        lda SLOT
        cmp #7
        bne .stay
        lda LVL
        beq .stay
        dec LVL
        bpl .write
.stay   lda ZK                  ; sickness: a house, one look in eight,
        bne .well
        lda LVL
        beq .well
        lda SLOT
        cmp #SICK_LUCK
        bne .well
        lda tbuf+3              ; that health does not serve,
        and DIG
        bne .well
        lda LVL                 ; crowded, at the largest size,
        cmp #3
        beq .sick
        lda DIRT                ; or beside a works,
        and #$07
        beq .well
        lda tbuf                ; in a block no park serves
        and DIG
        bne .well
.sick   dec LVL                 ; is a size smaller
        lda MSG
        bne .swr
        lda #NEWS_SICK
        jsr SimPost
.swr    jmp .write
.well   lda ZK
        lsr
        tax
        lda WANT,x
        beq .same
        lda LVL
        cmp #3
        bcs .same
        cmp #0
        beq .grow               ; a marked lot is always built on
        lda POWOK
        beq .same               ; bigger needs power
        cpx #0
        bne .grow
        lda DIRT                ; and a house beside a works stays small
        and #$07
        bne .same
        lda LVL                 ; and grows past size 2 only where a school serves
        cmp #2
        bcc .grow
        lda tbuf+2
        and DIG
        beq .same
.grow   jsr SimParked           ; the higher the tax, the more luck it takes,
        bcs .up                 ; but none for a house beside a park
        clc
        lda SLOT
        adc #3
        cmp RATE
        bcc .same
.up     inc LVL
        bne .write
.same   lda DIG+3               ; no change of size: of view?
        cmp DIG+2
        bne .write
        jmp .next
.write  jsr SimGet              ; lp back on the lot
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
        ora DIG+3
        jsr LotWr
.queue  ldx BX                  ; draw it again, if it is in the block shown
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
        lda #4                  ; and a soft tick: something in view has changed
        sta AUDC0
        sta AUDF0
        lda #2
        sta AUDV0
        sta SND
.next   inc SWX
        lda SWX
        cmp #WORLD_W
        bcc .out
        lda #0
        sta SWX
        inc SWY
        lda SWY
        and #7
        bne .row
        ldx SWY                 ; a row of blocks done: the fire houses seen in it count
        dex
        txa
        lsr
        lsr
        lsr
        tax
        jsr CoverTurn
.row    lda SWY
        cmp #WORLD_H
        bcc .out
        lda #0
        sta SWY
        jmp SimMonth
.out    rts

.crime  lda ZK                  ; a robbery: a shop, in a town of some size
        cmp #2
        bne .fout
        lda POP+1
        bne .city
        lda POP
        cmp #CRIME_POP
        bcc .fout
.city   lda #$80
        bne .hit
.fire   lda #0
.hit    sta DIRT                ; bit 7: a robbery, not a fire
        lda LVL                 ; a bare lot has nothing to burn or to take
        beq .fout
        jsr SimBlock
        stx SLOT
        sty DIG+1
        tya
        tax
        jsr CoverRd3
        ldx SLOT
        lda tbuf+1
        and SimBit,x
        bne .fout               ; safety serves the block: nothing happens
        lda MSG                 ; the news, unless there is news up already
        bne .done
        lda DIG+1
        asl
        asl
        asl
        sec                     ; + 1
        adc SLOT
        ora DIRT
        jsr SimPost
.done   lda DIRT
        bmi .robbed
        dec LVL                 ; a fire takes a size off the building
        jmp .write
.robbed ldx #S_ROB              ; a robbed shop pays no tax this year
        jsr StatRd
        clc
        adc LVL
        bcs .fout               ; (255 sizes are counted, and no more)
        jsr StatWr
.fout   jmp .next

.service
        stx ZK                  ; the service: 0 park, 1 safety, 2 school, 3 health
        lda SLOT
        lsr
        lsr
        lsr
        lsr
        sta LVL                 ; its rank
        clc                     ; its upkeep, in parks
        lda CPARK
        adc SvcKeep,x
        bcc .sk
        lda #255
.sk     sta CPARK
        clc                     ; counted, by rank
        lda SvcMul3,x
        adc LVL
        adc #S_CNT
        tax
        jsr StatInc
        lda #0
        sta DIRT                ; not 0: its rank has changed
        clc                     ; a change of rank waits for one like it: one visit in four
        lda ZK
        adc #S_PEND
        tax
        jsr StatRd
        tay
        beq .serve
        lda SvcFrom,y
        cmp LVL
        bne .serve
        lda RND
        lsr
        bcc .sr
        eor #$B8
.sr     sta RND
        and #3
        bne .serve
        lda SvcTo,y
        sta LVL
        lda #0
        jsr StatWr
        jsr SimGet
        lda LVL
        asl
        asl
        asl
        asl
        sta DIG
        lda SLOT
        and #$0F
        ora DIG
        jsr LotWr
        inc DIRT
.serve  jsr SimBlock            ; the blocks it serves: its own, and with rank more each way
        lda LVL
        sta DIG+3               ; its reach
        lda ZK
        cmp #3
        bne .reach
        inc DIG+3               ; health reaches a block further,
        lda DIG+3
        cmp #3
        bcc .reach
        lda #$FF                ; and a hospital the whole world
        sta DIG
        lda #0
        sta DIG+1
        lda #NBY
        bne .rows
.reach  lda DIG+3
        asl
        asl
        asl
        sta DIG
        txa
        ora DIG
        tax
        lda SimBit,x
        sta DIG                 ; across,
        tya
        sec
        sbc DIG+3
        sta DIG+1               ; and from this row of blocks,
        lda DIG+3
        asl
        adc #1
.rows   sta DIG+2               ; this many
.srow   lda DIG+1
        cmp #NBY
        bcs .snext
        ldx ZK
        clc
        adc SvcMul8,x
        tax
        lda DIG
        jsr CoverSet
.snext  inc DIG+1
        dec DIG+2
        bne .srow
        lda DIRT
        beq .sdone
        jmp .queue
.sdone  jmp .next

; SimPost: A is the news, for a few seconds.
        SUBROUTINE
SimPost ldx #S_NEWS
        jsr StatWr
        lda #NEWS_FRAMES
        sta MSG
        lda TD
        ora #$14
        sta TD
        rts

; SimBlock: the block the lot at WX, WY is in. X = the block across, Y = the
; block down.
        SUBROUTINE
SimBlock
        lda WY
        lsr
        lsr
        lsr
        tay
        ldx #NBX-1
        lda WX
.x      cmp SimMul12,x
        bcs .got
        dex
        bne .x
.got    rts

; SimServes: what serves the block of the lot at WX, WY. tbuf = the blocks
; the parks, fire houses and schools serve in its row of blocks, DIG = its
; block's bit there.
        SUBROUTINE
SimServes
        jsr SimBlock
        stx DIG
        tya
        tax
        jsr CoverRd3
        ldx DIG
        lda SimBit,x
        sta DIG
        rts

; SimParked: carry set if the lot being looked at is a house in a block a
; park serves.
        SUBROUTINE
SimParked
        lda ZK
        bne .no
        lda tbuf
        and DIG
        beq .no
        sec
        rts
.no     clc
        rts

; SimFloodMon: carry set in the month of a flood. SimFloodOn: carry set
; from then until the water has gone.
        SUBROUTINE
SimFloodMon
        lda FLD
        beq .no
        lda MON
        cmp #FLOOD_MON
        beq .yes
.no     clc
.yes    rts
SimFloodOn
        lda FLD
        beq .no
        lda MON
        cmp #FLOOD_MON
        bcc .no
        cmp #FLOOD_END
        bcs .no
        sec
        rts

; SimFar: carry set if there is water two lots north, east, south or west
; of the lot at WX, WY.
        SUBROUTINE
SimFar  dec WY
        dec WY
        jsr SimGet
        inc WY
        inc WY
        cmp #K_WATER
        beq .yes
        inc WY
        inc WY
        jsr SimGet
        dec WY
        dec WY
        cmp #K_WATER
        beq .yes
        inc WX
        inc WX
        jsr SimGet
        dec WX
        dec WX
        cmp #K_WATER
        beq .yes
        dec WX
        dec WX
        jsr SimGet
        inc WX
        inc WX
        cmp #K_WATER
        beq .yes
        clc
.yes    rts

; SimLook: note whether the lot at WX, WY is a road, a park (bit 7 of
; DIRT), water (bit 6), a levee (bit 5) or a built works.
        SUBROUTINE
SimLook jsr SimGet
        cmp #K_ROAD
        bne .notroad
        inc ACC
        rts
.notroad
        cmp #K_WATER
        bne .notwater
        lda DIRT
        ora #$40
        sta DIRT
        rts
.notwater
        cmp #K_LEVEE
        bne .notlevee
        lda DIRT
        ora #$20
        sta DIRT
        rts
.notlevee
        cmp #K_TREES
        beq .view
        tax
        and #$0F
        cmp #K_PARK             ; a park of any rank
        beq .view
        cmp #K_WORKS            ; a works of size 1 or more
        bne .out
        cpx #$16
        bcc .out
        inc DIRT
.out    rts
.view   lda DIRT
        ora #$10
        sta DIRT
        rts

; SimMonth: the month's sums. This pass's counts become the town's, and
; from them what the town wants next month:
;   houses  while people < 2 x (shops + works) + 4
;   shops   while 3 x shops < people
;   works   while 3 x works < people
;   and power is enough while people + shops + works < stations x POWER_CAP.
; All in sizes, 16 bits. T is t0 and mb, U is pSL and pSH.
; Every twelfth month SimYear does the year's.
T       = t0
TH      = mb
U       = pSL
UH      = pSH
        SUBROUTINE
SimMonth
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
        clc                     ; U = T + people: every size in the town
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
        ldx #4
        jsr SimShift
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
        lda U                   ; every size < T ?
        cmp T
        lda UH
        sbc TH
        bcs .done
        inc POWOK
.done   lda TD                  ; the people, the lot's size and the needs may have changed
        ora #$2C
        sta TD
        inc MON
        lda FLD                 ; a flood year's news: the warning, then the flood
        beq .nofl
        ldy MON
        lda #NEWS_RISING
        cpy #FLOOD_WARN
        beq .post
        cpy #FLOOD_MON
        bne .nofl
        clc
        adc FLD
.post   jsr SimPost
.nofl   lda MON
        cmp #12
        bcc .month
        jsr SimYear
.month  lda MON                 ; the subjects: the people served are counted in one
        cmp #SUBJ_MON           ; month's pass, and graded at its end
        bne .nosrv
        ldx #S_SRV
        ldy #S_SRV+8
        jsr StatZero
.nosrv  lda MON
        cmp #SUBJ_MON+1
        bne .nosubj
        ldx #3
.subj   ldy #0
        jsr Sim2Call
        dex
        bpl .subj
.nosubj ldx MON                 ; as months 2 to 5 begin, a service's ranks are looked at,
        cpx #2                  ; from the counts of the month before
        bcc .zero
        cpx #6
        bcs .zero
        dex
        dex
        ldy #1
        jsr Sim2Call
.zero   ldx MON                 ; and the counts start afresh for months 1 to 4 only:
        beq .nozero             ; the year's end has enough to do
        cpx #5
        bcs .nozero
        ldx #S_CNT
        ldy #S_CNT+12
        jsr StatZero
.nozero lda MON                 ; a month into the goal's year, the final grade
        cmp #1
        bne .nofin
        lda YEAR
        cmp #GOAL_YEAR
        bne .nofin
        ldy #2
        jsr Sim2Call
.nofin  ldx #S_VAL              ; the next pass counts the views again
        ldy #S_VAL+2
        jsr StatZero
        lda #0
        sta CROAD
        sta CROAD+1
        sta CPARK
        sta CROOM
        rts

; SimShift: T = A, shifted left X times.
        SUBROUTINE
SimShift
        sta T
        lda #0
        sta TH
.s      asl T
        rol TH
        dex
        bne .s
        rts

; SimYear: the year's end. Tax comes in: the rate x 2 for every size in the
; town, which U holds. Upkeep goes out: KEEP_ROAD for each road lot,
; KEEP_STATION for each station, KEEP_PARK for each park. A town that cannot
; pay has nothing left and is in debt; twice running, it is bankrupt.
; The tax, the upkeep, the year's grade and the three counts are kept in
; the cartridge's RAM for the report card (card.inc).
        IF KEEP_ROAD != 1 || KEEP_STATION != 20 || KEEP_PARK != 5 || KEEP_FIRE != 4 * KEEP_PARK
            ECHO "SimYear has the costs of upkeep built in: change it with them"
            ERR
        ENDIF
        SUBROUTINE
SimYear lda #0
        sta MON
        sta NETS
        ldx #S_NEWS             ; the news is the year's
        jsr StatWr
        lda RND                 ; next year's flood: one year in four, and
        lsr                     ; one flood in four a big one
        bcc .fr
        eor #$B8
.fr     sta RND
        ldx #0
        and #3
        bne .fset
        inx
        lda RND
        and #$0C
        bne .fset
        inx
.fset   stx FLD
        lda YEAR
        cmp #99
        bcs .tax
        inc YEAR
.tax    ldx #S_VAL              ; a house with a view counts twice
        jsr StatRd
        clc
        adc U
        sta U
        php
        inx
        jsr StatRd
        plp
        adc UH
        sta UH
        ldx #S_ROB              ; and a robbed shop not at all
        jsr StatRd
        sta DIG
        lda #0
        jsr StatWr
        sec
        lda U
        sbc DIG
        sta U
        bcs .robd
        dec UH
        bpl .robd
        lda #0
        sta U
        sta UH
.robd   asl U                   ; U = sizes x 2
        rol UH
        lda #0                  ; NET = U x the rate
        sta NET
        sta NET+1
        ldx RATE
        beq .keep
.mul    clc
        lda NET
        adc U
        sta NET
        lda NET+1
        adc UH
        sta NET+1
        bcs .most               ; too much to count
        dex
        bne .mul
        lda NET
        cmp #<(MAX_SUM+1)
        lda NET+1
        sbc #>(MAX_SUM+1)
        bcc .keep
.most   lda #<MAX_SUM           ; a year's tax is counted no higher
        sta NET
        lda #>MAX_SUM
        sta NET+1
.keep   ldx #S_TAX              ; kept for the report card
        lda NET
        jsr StatWr
        inx
        lda NET+1
        jsr StatWr
        lda CROAD               ; U = upkeep: the roads,
        sta U
        lda CROAD+1
        sta UH
        lda STN                 ; the stations, 20 each: x 16 and x 4,
        ldx #2
        jsr SimShift
        jsr SimAddT
        asl T
        rol TH
        asl T
        rol TH
        jsr SimAddT
        lda CPARK               ; and the parks, 5 each: x 4 and x 1
        ldx #2
        jsr SimShift
        jsr SimAddT
        clc
        lda U
        adc CPARK
        sta U
        bcc .net
        inc UH
.net    lda U                   ; nor is its upkeep
        cmp #<(MAX_SUM+1)
        lda UH
        sbc #>(MAX_SUM+1)
        bcc .kept2
        lda #<MAX_SUM
        sta U
        lda #>MAX_SUM
        sta UH
.kept2  ldx #S_KEEP
        lda U
        jsr StatWr
        inx
        lda UH
        jsr StatWr
        sec                     ; NET = tax - upkeep
        lda NET
        sbc U
        sta NET
        lda NET+1
        sbc UH
        sta NET+1
        bcs .gain
        inc NETS                ; a loss: turn it over, and take it from the funds
        sec
        lda #0
        sbc NET
        sta NET
        lda #0
        sbc NET+1
        sta NET+1
        sec
        lda FUNDS
        sbc NET
        sta FUNDS
        lda FUNDS+1
        sbc NET+1
        sta FUNDS+1
        bcs .paid
        lda #0                  ; it cannot pay
        sta FUNDS
        sta FUNDS+1
        inc DEBT
        bne .news
.gain   clc
        lda FUNDS
        adc NET
        sta FUNDS
        lda FUNDS+1
        adc NET+1
        sta FUNDS+1
        bcs .full
        lda FUNDS               ; no more than MAX_FUNDS
        cmp #<(MAX_FUNDS+1)
        lda FUNDS+1
        sbc #>(MAX_FUNDS+1)
        bcc .paid
.full   lda #<MAX_FUNDS
        sta FUNDS
        lda #>MAX_FUNDS
        sta FUNDS+1
.paid   lda #0
        sta DEBT
.news   ldx #0                  ; the year's grade: A, and one lower for each of
        lda NETS                ; a year that lost money,
        beq .g1
        inx
.g1     lda DEBT                ; a bill the town could not pay,
        beq .g2
        inx
.g2     lda POWOK               ; too little power,
        bne .g3
        inx
.g3     stx SLOT
        ldx #S_YPOP             ; and people no more than a year before
        jsr StatRd
        sta WX
        inx
        jsr StatRd
        sta WY
        lda WX
        cmp POP
        lda WY
        sbc POP+1
        bcc .g4
        lda CROOM               ; unless every house lot is as big as it gets
        beq .g4
        inc SLOT
.g4     lda DEBT                ; and a bankrupt town gets F
        cmp #2
        bcc .g5
        lda #4
        sta SLOT
.g5     ldx #S_GRADE
        lda SLOT
        jsr StatWr
        ldx #S_WON              ; the goal: a city. The year it became one is kept
        jsr StatRd
        cmp #0
        bne .goal
        lda POP+1
        bne .city
        lda POP
        cmp #RANK_CITY
        bcc .goal
.city   lda YEAR
        jsr StatWr
.goal   ldx #5                  ; this year's end is the next one's year before
.kept   lda POP,x
        jsr StatWr
        dex
        bpl .kept
        lda #200                ; the year's news, for a few seconds
        sta MSG
        lda TD
        ora #$16                ; with the funds
        sta TD
        rts

; SimAddT: U = U + T.
SimAddT clc
        lda U
        adc T
        sta U
        lda UH
        adc TH
        sta UH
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

SimMul12 .byte 0, 12, 24, 36, 48, 60, 72, 84
SimBit  .byte 1, 2, 4, 8, 16, 32, 64, 128             ; a block's bit, and after it the blocks a service
        .byte 3, 7, 14, 28, 56, 112, 224, 192           ; of rank 1 serves across,
        .byte 7, 15, 31, 62, 124, 248, 240, 224         ; and of rank 2
SvcMul3 .byte 0, 3, 6, 9
SvcKeep .byte 1, 4, 2, 4
SvcFrom .byte 0, 0, 1, 2, 1
SvcTo   .byte 0, 1, 2, 1, 0
        IF SVC_TABLES_OK != 1
            ECHO "SvcKeep, SvcFrom and SvcTo are tools/town.py's SVC_KEEP, P_FROM and P_TO: change them together"
            ERR
        ENDIF
SvcMul8 .byte 0, 8, 16, 24
