; The two lines of text under the block. They live in the rules' slice, where
; there is room, and the block's room calls BlockText through the fixed slice.
;
;   HOUSE    $10 $1980 P0018        the tool and its cost, the funds, the people
;   ON HOUSE   2NEED HSW PWR        the lot under the cursor, what the town needs
;
; At a year's end the lot's place shows the year's news for a few seconds:
;   YR02 +0264 B                    tax less upkeep, and the year's grade
;   NOW A CITY!                     in the year the town reaches 120 people: the goal
; when a building burns down, and no other news is up:
;   FIRE IN E4                      the block it was in
;   ROBBERY E4                      a shop robbed, and the block
;   SICKNESS                        a house a size smaller: no health, and a works beside it or no park
; and in a flood year:
;   WATER RISING                    a month before the flood
;   FLOOD!  or  BIG FLOOD!          when it comes
; and a month into year 25:
;   FINAL:  B                       the final grade, by the focus
; when a press did nothing, why, for a second and a half (block.inc, BlockSay):
;   NO MONEY  NOT ON WATER  CLEAR FIRST  NOTHING HERE  ALREADY HERE  HOLD RESET
; and for good when the town is bankrupt:
;   BANKRUPT
;
; BlockText draws one of the pieces asked for in TD, the lowest bit first.
; The news has a tune of four notes, on the second voice. No memory is
; spent on it: the note is worked out from how long the news has left to
; show (MSG), every 8 frames. The year's news starts at 200 frames and plays
; while MSG / 8 is 24 to 21. A fire's or a flood's starts at 152 and plays
; while it is 18 to 15.
;   the year's: rising for a profit, falling for a loss, low in debt
;   a fire: an alarm     water rising: two low notes     a flood: a rumble
;   a robbery: low, and a step down
;   the final grade: a fanfare
; A note is one byte: the pitch in its low 5 bits, the kind of sound in its
; top 3, and 0 is silence. Each tune is stored last note first.
        jmp BlockText           ; FarCall comes in at the slice's start

        SUBROUTINE
SndStep lda TD
        and #$BF
        sta TD
        lda MSG
        lsr
        lsr
        lsr
        sec
        sbc #15
        bcc .quiet
        cmp #4
        bcc .event
        sbc #6
        bcc .quiet
        cmp #4
        bcs .quiet
        ldx DEBT
        bne .debt
        ldx NETS
        beq .play
        ora #4                  ; a loss
        bne .play
.debt   ora #8
        bne .play
.event  sta t0
        ldx #S_NEWS
        jsr StatRd
        tax
        beq .quiet              ; the year's news, on its way out
        bmi .rob
        lda #12                 ; a fire
        cpx #65
        bcc .add
        lda #16                 ; water rising
        cpx #66
        bcc .add
        lda #20                 ; a flood
        cpx #68
        bcc .add
        lda #16                 ; sickness: the low notes again
        cpx #NEWS_SICK
        beq .add
        lda #24                 ; the final grade
        bne .add
.rob    lda #28
.add    ora t0
.play   tax
        lda SndNote,x
        beq .vol
        sta AUDF1
        lsr
        lsr
        lsr
        lsr
        lsr
        sta AUDC1
        lda #5
        bne .vol
.quiet  lda #0
.vol    sta AUDV1
        rts
SndNote .byte $8B, $8F, $93, $97        ; a profit: rising
        .byte $9F, $97, $93, $8F        ; a loss: falling
        .byte $CC, $C9, $C7, $C5        ; in debt: low, and lower
        .byte $8F, $8B, $8F, $8B        ; a fire: an alarm
        .byte $00, $C3, $00, $C3        ; water rising: two low notes
        .byte $FA, $F2, $EC, $E8        ; a flood: a rumble, falling
        .byte $87, $8F, $8B, $8F        ; the final grade
        .byte $C9, $00, $C5, $C5        ; a robbery: low, and a step down

        SUBROUTINE
BlockText
        bit TD
        bvc .nosnd
        jmp SndStep
.nosnd  lda TD
        lsr
        bcc .t1
        lda TD                  ; bit 0: the tool
        and #$FE
        sta TD
        ldx TOOL
        clc
        lda #<ToolName
        adc TextMul12,x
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
.out    rts
.t1     lsr
        bcc .t2
        lda TD                  ; bit 1: the funds
        and #$FD
        sta TD
        lda #ST_ROW
        sta trow
        lda #12
        sta tcol
        STR TextFunds, 2
        lda FUNDS
        ldy FUNDS+1
        jsr BlockDigits
        lda #14
        sta tcol
        lda #4
        jmp BlockZp
.t2     lsr
        bcs .lot
        jmp .t3
.lot    lda TD                  ; bit 2: the lot under the cursor, or the news
        and #$FB
        sta TD
        lda #KN_ROW
        sta trow
        lda #0
        sta tcol
        lda DEBT
        cmp #2
        bcc .alive
        STR TextBankrupt, 12
        rts
.alive  lda MSG
        bne .news
        jmp .name
.news   ldx #S_NEWS             ; a fire's news
        jsr StatRd
        cmp #0
        beq .year
        bmi .rob
        cmp #NEWS_RISING
        bcs .flood
        STR TextFire, 8
        rts
.rob    STR TextRob, 8
        rts
.flood  sbc #NEWS_RISING        ; carry is set
        tax
        clc
        lda #<FloodNews
        adc TextMul12,x
        sta tptr
        lda #>FloodNews
        adc #0
        sta tptr+1
        lda #8
        sta tlen
        jmp DrawStr
.year   ldx #S_WON              ; the year it became a city says so
        jsr StatRd
        cmp YEAR
        bne .sum
        ldx #S_TERM
        jsr StatRd
        cmp #TERM_25
        beq .city
        STR TextGoal, 12
        rts
.city   STR TextCity, 12
        rts
.sum    STR TextYear, 2         ; YR02 +
        ldx #"0"
        lda YEAR
.tens   cmp #10
        bcc .units
        sbc #10
        inx
        bne .tens
.units  ora #"0"
        sta DIG+1
        stx DIG
        lda #2
        sta tcol
        lda #2
        jsr BlockZp
        lda #" "
        sta DIG
        ldx #"+"
        lda NETS
        beq .sign
        ldx #"-"
.sign   stx DIG+1
        lda #4
        sta tcol
        lda #2
        jmp BlockZp
.name   clc                     ; the lot: its place in the world, then its name and size
        ldx BX
        lda CX
        adc TextMul12,x
        sta WX
        lda BY
        asl
        asl
        asl
        clc
        adc CY
        sta WY
        jsr SimGet
        sta SLOT
        and #$0F
        tax
        lda SLOT
        and #$40
        beq .kind
        ldx #K_FLOODED
.kind   ldy #0                  ; a service is named by its rank
        cpx #K_PARK
        beq .svc
        ldy #3
        cpx #K_FIRE
        beq .svc
        ldy #6
        cpx #K_SCHOOL
        beq .svc
        ldy #9
        cpx #K_HEALTH
        bne .plain
.svc    sty DIG
        lda SLOT
        lsr
        lsr
        lsr
        lsr
        clc
        adc DIG
        tax
        clc
        lda #<SvcName
        adc TextMul10,x
        sta tptr
        lda #>SvcName
        bne .named
.plain  clc
        lda #<KindName
        adc TextMul10,x
        sta tptr
        lda #>KindName
.named  adc #0
        sta tptr+1
        lda #10
        sta tlen
        jsr DrawStr
        lda #" "
        sta DIG
        sta DIG+1
        lda SLOT
        and #$40
        bne .nosize
        lda SLOT
        and #$0F
        cmp #K_HOUSE
        bcc .nosize
        cmp #K_WORKS+1
        bcs .nosize
        lda SLOT
        bpl .noview
        ldx #"+"                ; a house with a view
        stx DIG
.noview
        lsr
        lsr
        lsr
        lsr
        and #3
        ora #"0"
        sta DIG+1
.nosize lda #10
        sta tcol
        lda #2
        jmp BlockZp
.t3     lsr
        bcc .t4
        lda TD                  ; bit 3: what the town needs
        and #$F7
        sta TD
        lda #KN_ROW
        sta trow
        lda #12
        sta tcol
        STR TextNeed, 4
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
        STR TextPwr, 4
        rts
.nopwr  STR TextNoPwr, 4
        rts
.t4     lsr
        bcs .b4
        jmp .t5
.b4     lda TD                  ; bit 4: the news' second half, the sum
        and #$EF
        sta TD
        lda MSG
        beq .d4
        lda DEBT
        cmp #2
        bcc .n4
.d4     rts
.n4     ldx #S_NEWS             ; a fire's: the block's name
        jsr StatRd
        cmp #0
        beq .sum2
        and #$7F                ; (a robbery's: the block's name too)
        cmp #NEWS_RISING
        bcc .fire4
        sbc #NEWS_RISING        ; a flood's: the rest of its words
        tax
        cpx #NEWS_FINAL-NEWS_RISING
        bne .words
        ldx #S_FINAL            ; the final grade's: its letter
        jsr StatRd
        tax
        lda TextGrade-1,x
        sta DIG
        lda #" "
        sta DIG+1
        sta DIG+2
        sta DIG+3
        lda #KN_ROW
        sta trow
        lda #8
        sta tcol
        lda #4
        jmp BlockZp
.words
        clc
        lda #<(FloodNews+8)
        adc TextMul12,x
        sta tptr
        lda #>(FloodNews+8)
        adc #0
        sta tptr+1
        lda #KN_ROW
        sta trow
        lda #8
        sta tcol
        lda #4
        sta tlen
        jmp DrawStr
.fire4  sec
        sbc #1
        pha
        and #7
        clc
        adc #"A"
        sta DIG
        pla
        lsr
        lsr
        lsr
        clc
        adc #"1"
        sta DIG+1
        lda #" "
        sta DIG+2
        sta DIG+3
        lda #KN_ROW
        sta trow
        lda #8
        sta tcol
        lda #4
        jmp BlockZp
.sum2   ldx #S_WON
        jsr StatRd
        cmp YEAR
        beq .done
        lda NET
        ldy NET+1
        jsr BlockDigits
        lda #KN_ROW
        sta trow
        lda #6
        sta tcol
        lda #4
        jsr BlockZp
        lda #" "                ; and the year's grade
        sta DIG
        ldx #S_GRADE
        jsr StatRd
        tax
        lda TextGrade,x
        sta DIG+1
        lda #10
        sta tcol
        lda #2
        jmp BlockZp
.t5     lda TD                  ; bit 5: the people
        and #$DF
        sta TD
        lda #ST_ROW
        sta trow
        lda #18
        sta tcol
        STR TextPop, 2
        lda POP
        ldy POP+1
        jsr BlockDigits
        lda #20
        sta tcol
        lda #4
        jmp BlockZp
.done   rts

; BlockNeedChar: A = the letter for need X (0 house, 1 shop, 2 works) if the
; town wants it, or a space.
        SUBROUTINE
BlockNeedChar
        lda WANT,x
        beq .blank
        lda TextNeedChar,x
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

; BlockDigits: the number in A (low) and Y (high), 0 to 9999, as four
; characters in DIG.
        SUBROUTINE
BlockDigits
        sta WX
        sty WY
        ldx #0
.place  ldy #"0"
.sub    sec
        lda WX
        sbc TextTenLo,x
        pha
        lda WY
        sbc TextTenHi,x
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

TextTenLo   .byte <1000, <100, <10
TextTenHi   .byte >1000, >100, >10
TextFunds   .byte " $"
TextPop     .byte " P"
TextYear    .byte "YR"
TextNeed    .byte "NEED"
TextNeedChar .byte "HSW"
TextPwr     .byte " PWR"
TextNoPwr   .byte "    "
TextGrade   .byte "ABCDF-"
TextCity    .byte "NOW A CITY! "
TextGoal    .byte "GOAL REACHED"
TextFire    .byte "FIRE IN "
TextRob     .byte "ROBBERY "
TextBankrupt .byte "BANKRUPT    "
TextMul12   .byte 0, 12, 24, 36, 48, 60, 72, 84, 96, 108, 120, 132, 144, 156
        IF NTOOLS > 14
            ECHO "TextMul12 is too short for the tools"
            ERR
        ENDIF
TextMul10   .byte 0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120, 130
