; The rules' sums that come once a month or less, in a slice of their own:
; the rules' slice is full. SimMonth calls Sim2 through the fixed slice
; (Sim2Call) with Y = which: 0 a subject's grade, 1 a service's ranks,
; 2 the final grade. X is the service, and is kept.
        SUBROUTINE
Sim2    cpy #1
        bcc SimSubject
        beq .rerank
        jmp SimFinal
.rerank jmp SimRerank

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

; SimRerank: what to do about service X's ranks, from the last month's counts.
; Of every 4 one should be rank 1 or more, and of every 16 one rank 2. The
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
.b      sta WY                  ; all of them
        lsr
        lsr
        lsr
        lsr
        cmp U                   ; a sixteenth, against rank 2
        beq .mid
        bcc .down2
        ldy #2                  ; too few: a rank 1 goes up, if there is one
        lda TH
        bne .set
        beq .mid
.down2  ldy #3                  ; too many: one comes down
        bne .set
.mid    lda WY
        lsr
        lsr
        cmp UH                  ; a quarter, against rank 1 or more
        beq .none
        bcc .down1
        ldy #1                  ; too few: a rank 0 goes up
        lda T
        bne .set
        beq .none
.down1  ldy #4                  ; too many: a rank 1 comes down
        lda TH
        bne .set
.none   ldy #0
.set    clc
        lda WX
        adc #S_PEND
        tax
        tya
        jmp StatWr

; SimFinal: the final grade, a month into year GOAL_YEAR, by the focus
; chosen on the title screen. It is given once, kept as grade + 1, and is
; the news.
;   MONEY      by the funds: FinalLo and FinalHi are the least for A to D
;   LEARNING   the schools' subject, and F in debt
;   LEISURE    the parks' subject, and F in debt
;   ALL ROUND  the worst of the year's grade and the four subjects
; A subject with no grade counts as F.
        SUBROUTINE
SimFinal
        ldx #S_FINAL
        jsr StatRd
        cmp #0
        bne .out
        ldx #S_FOCUS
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
.money  ldx #0
.m      lda FUNDS
        cmp FinalLo,x
        lda FUNDS+1
        sbc FinalHi,x
        bcs .got
        inx
        cpx #4
        bne .m
.got    txa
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
.out    rts
.fix    cmp #NO_GRADE
        bcc .f
        lda #4
.f      rts

Sim2Mul3 .byte 0, 3, 6, 9
        include "svc.inc"
