; The rules' sums that come once a month or less, in a slice of their own:
; the rules' slice is full. SimMonth calls Sim2 through the fixed slice
; (Sim2Call) with Y = which: 0 a subject's grade, 1 a service's ranks,
; 2 the final grade, 3 the year's end. X is the service, and is kept.
        SUBROUTINE
Sim2    cpy #1
        bcc SimSubject
        beq .rerank
        cpy #3
        beq .year
        jmp SimFinal
.rerank jmp SimRerank
.year   jmp SimYear

; SimSubject: the grade of service X's subject, from the people it serves
; and all the people: A, and one lower as the share it does not serve
; passes an eighth, a quarter, a half, three quarters. X is kept.
        SUBROUTINE
SimSubject
        stx WX
        ldy #NO_GRADE           ; no people, no grade
        lda POP
        ora POP+1
        beq .got
        txa
        asl
        clc
        adc #S_SRV
        tax
        jsr StatRd
        sta T
        inx
        jsr StatRd
        sta TH
        sec                     ; U = the people it does not serve
        lda POP
        sbc T
        sta U
        lda POP+1
        sbc TH
        sta UH
        lda POP+1               ; T = half the people
        lsr
        sta TH
        sta DIG+1
        lda POP
        ror
        sta T
        sta DIG
        lsr TH                  ; a quarter
        ror T
        lda T
        sta DIG+2
        lda TH
        sta DIG+3
        ldy #4
        clc                     ; three quarters
        lda T
        adc DIG
        sta T
        lda TH
        adc DIG+1
        sta TH
        jsr .more
        bcc .got
        dey
        lda DIG
        sta T
        lda DIG+1
        sta TH
        jsr .more
        bcc .got
        dey
        lda DIG+2
        sta T
        lda DIG+3
        sta TH
        jsr .more
        bcc .got
        dey
        lsr TH                  ; an eighth
        ror T
        jsr .more
        bcc .got
        dey
.got    clc
        lda WX
        adc #S_SUBJ
        tax
        tya
        jsr StatWr
        ldx WX
        rts
.more   lda T                   ; carry clear if U is more than T
        cmp U
        lda TH
        sbc UH
        rts

; SimRerank: what to do about service X's ranks, from the last month's counts
; and the town's people. A middle rank or better is earned for every 64
; people and lost under 32 for each; a top rank for every 256, and lost
; under 128. The gap keeps a town on the edge from going up and down. The
; change waits in S_PEND for the rules to meet a building of the right rank.
        SUBROUTINE
SimRerank
        stx WX
        clc
        lda Sim2Mul3,x
        adc #S_CNT
        tax
        jsr StatRd
        sta T                   ; rank 0
        inx
        jsr StatRd
        sta TH                  ; rank 1
        inx
        jsr StatRd
        sta U                   ; rank 2
        clc
        lda TH
        adc U
        bcc .a
        lda #255
.a      sta UH                  ; rank 1 or more
        clc
        adc T
        bcc .b
        lda #255
.b      lda POP+1               ; the ranks are earned by the town's people:
        sta WY
        lda POP
        ldy #5
.sh     lsr WY
        ror
        dey
        bne .sh
        ldy WY
        beq .p5
        lda #255
.p5     sta DIG                 ; people / 32,
        lsr
        sta DIG+1               ; / 64,
        lsr
        sta DIG+2               ; / 128,
        lsr
        sta DIG+3               ; / 256
        lda U                   ; a top rank for every 256 people, if a middle one can go up
        cmp DIG+3
        bcs .a2
        ldy #2
        lda TH
        bne .set
.a2     lda DIG+2               ; and lost when there are under 128 for each
        cmp U
        bcs .a3
        ldy #3
        bne .set
.a3     lda UH                  ; a middle rank or better for every 64 people
        cmp DIG+1
        bcs .a4
        ldy #1
        lda T
        bne .set
.a4     lda DIG                 ; and lost when there are under 32 for each
        cmp UH
        bcs .none
        ldy #4
        lda TH
        bne .set
.none   ldy #0
.set    clc
        lda WX
        adc #S_PEND
        tax
        tya
        jmp StatWr

; SimFinal: the final grade, a month into the goal's year, by the focus
; chosen on the title screen. It is given once, kept as grade + 1, and is
; the news.
;   MONEY      by the funds: FinalLo and FinalHi are the least for A to D,
;              the funds, or in a game of 10 years what the last year
;              made, its tax less its upkeep
;   LEARNING   the schools' subject, and F in debt
;   LEISURE    the parks' subject, and F in debt
;   ALL ROUND  the worst of the year's grade and the four subjects
; A subject with no grade counts as F.
        SUBROUTINE
SimFinal
        ldx #S_FINAL
        jsr StatRd
        cmp #0
        beq .give
        rts
.give   ldx #S_FOCUS
        jsr StatRd
        cmp #0
        beq .money
        cmp #3
        beq .all
        ldx #S_SUBJ+2           ; learning: the schools'
        cmp #1
        beq .one
        ldx #S_SUBJ             ; leisure: the parks'
.one    jsr StatRd
        jsr .fix
        ldy DEBT
        beq .store
        lda #4
        bne .store
.all    ldx #S_GRADE
        jsr StatRd
        jsr .fix
        sta T
        ldx #S_SUBJ+3
.next   jsr StatRd
        jsr .fix
        cmp T
        bcc .less
        sta T
.less   dex
        cpx #S_SUBJ
        bcs .next
        lda T
        bpl .store
.money  ldx #S_TERM
        jsr StatRd
        tax
        lda FinalAt,x
        sta T
        bne .held
        ldx #S_KEEP
        jsr StatRd
        sta DIG
        inx
        jsr StatRd
        sta DIG+1
        ldx #S_TAX
        jsr StatRd
        sec
        sbc DIG
        sta DIG
        inx
        jsr StatRd
        sbc DIG+1
        sta DIG+1
        bcc .poor               ; it lost money,
        lda DEBT                ; or owes some: an F
        beq .sum
.poor   lda #4
        bne .store
.held   lda FUNDS
        sta DIG
        lda FUNDS+1
        sta DIG+1
.sum    ldx T
.m      lda DIG
        cmp FinalLo,x
        lda DIG+1
        sbc FinalHi,x
        bcs .got
        inx
        lda FinalLo,x           ; (0 after the four)
        bne .m
.got    txa
        sec
        sbc T
.store  clc
        adc #1
        ldx #S_FINAL
        jsr StatWr
        ldx #S_NEWS
        lda #NEWS_FINAL
        jsr StatWr
        lda #250
        sta MSG
        lda TD
        ora #$14
        sta TD
        lda #FIN_FIRST          ; and the final grade's own screen comes up (office.inc)
        sta CARD
.out    rts
.fix    cmp #NO_GRADE
        bcc .f
        lda #4
.f      rts

; SimYear: the year's end. Tax comes in: the rate for every size in the
; town, which U holds. Upkeep goes out: KEEP_ROAD for each road lot,
; KEEP_STATION for each station, KEEP_PARK for each park. A town that cannot
; pay has nothing left and is in debt; twice running, it is bankrupt.
; The tax, the upkeep, the year's grade and the three counts are kept in
; the cartridge's RAM for the report card (card.inc).
        IF TAX_PER != 1 || KEEP_ROAD != 4 || KEEP_STATION != 64 || KEEP_PARK != 5 || KEEP_FIRE != 4 * KEEP_PARK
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
.tax    ldx #S_VAL+1            ; a house with a view counts twice
        jsr StatRd              ; (nothing is pushed here: the stack has no room)
        sta DIG
        dex
        jsr StatRd
        clc
        adc U
        sta U
        lda DIG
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
.robd   lda #0                  ; NET = U (the sizes) x the rate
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
        lda CROAD               ; U = upkeep: the roads, 4 each,
        sta U
        lda CROAD+1
        sta UH
        asl U
        rol UH
        asl U
        rol UH
        lda STN                 ; the stations, 64 each,
        ldx #6
        jsr Sim2Shift
        jsr Sim2AddT
        lda CPARK               ; and the parks, 5 each: x 4 and x 1
        ldx #2
        jsr Sim2Shift
        jsr Sim2AddT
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
        lda RND                 ; the year's windfall, by chance:
        lsr
        bcc .lr
        eor #$B8
.lr     sta RND
        ldy #0
        lda SLOT                ; a state grant, one year of grade A in four,
        bne .nogr
        lda RND
        and #$18
        bne .nogr
        clc
        lda FUNDS
        adc #<GRANT
        sta FUNDS
        lda FUNDS+1
        adc #>GRANT
        sta FUNDS+1
        lda FUNDS
        cmp #<(MAX_FUNDS+1)
        lda FUNDS+1
        sbc #>(MAX_FUNDS+1)
        bcc .gr
        lda #<MAX_FUNDS
        sta FUNDS
        lda #>MAX_FUNDS
        sta FUNDS+1
.gr     ldy #3
        bne .luck
.nogr   lda RND
        and #7
        bne .nob
        lda WANT                ; a boom year, one in eight, if the town wants houses,
        beq .luck
        iny
        bne .luck
.nob    cmp #1
        bne .luck
        ldx #S_SUBJ             ; or a town fair, one in eight, if leisure's grade is A or B
        jsr StatRd
        ldy #0
        cmp #2
        bcs .luck
        ldy #2
.luck   tya
        ldx #S_LUCK
        jsr StatWr
        ldx #S_WON              ; the goal: so many people. The year it was met is kept
        jsr StatRd
        cmp #0
        bne .goal
        ldx #S_GOALL
        jsr StatRd
        sta DIG
        inx
        jsr StatRd
        cmp POP+1
        bcc .city
        bne .goal
        lda POP
        cmp DIG
        bcc .goal
.city   lda YEAR
        ldx #S_WON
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

; Sim2Shift: T = A, shifted left X times. Sim2AddT: U = U + T. (The rules'
; slice has its own.)
        SUBROUTINE
Sim2Shift
        sta T
        lda #0
        sta TH
.s      asl T
        rol TH
        dex
        bne .s
        rts
Sim2AddT
        clc
        lda U
        adc T
        sta U
        lda UH
        adc TH
        sta UH
        rts

Sim2Mul3 .byte 0, 3, 6, 9
        include "svc.inc"
