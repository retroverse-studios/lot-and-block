; The report of the town, as the message of a QR code and its correction, for
; code.inc. tools/report.py says what each byte is and tools/send.py makes
; the same message.
;
; First the report: 17 bytes, and 3 for each year kept, to RAM bank RAM_REP.
; Then the message, to RAM_MSG: the page's address, the letters after it, six
; bits of the report each, and filler to 156 bytes. Then 20 bytes for each
; half of the message, from which a phone can mend squares it misreads.

        SUBROUTINE
PackWork
        ldx QST
        lda INTIM
        bmi .out
        cmp PkNeed-QS_MOST,x
        bcc .out
        cpx #QS_WALK            ; the rest is code.inc's
        bcs .out
        jsr .do
        jmp PackWork
.out    rts
.do     lda PkHi-QS_MOST,x
        pha
        lda PkLo-QS_MOST,x
        pha
        rts
PkNeed  .byte 39, 23, 24, 18, 10, 24, 0         ; timer ticks for a piece of each kind: 36.1, 19.4, 21.1, 15.3, 6.8 and 21.5 at most, measured
PkLo    .byte <(PkMost-1), <(PkTown-1), <(PkGrades-1), <(PkYear-1), <(PkText-1), <(PkFix-1)
PkHi    .byte >(PkMost-1), >(PkTown-1), >(PkGrades-1), >(PkYear-1), >(PkText-1), >(PkFix-1)

; ---------------------------------------------------------------- the report
; PkMost: how often to halve the people, and then the money, so that the
; largest year fits a byte. All the high bytes together have the same top bit
; as the largest of them.
        SUBROUTINE
PkMost  ldx #S_HISTN
        jsr StatRd
        sta PKY
        lda #0
        sta PKN
.year   dec PKY
        bmi .most
        ldx QI
        lda PkHighs,x
        jsr PkYearRd
        ora PKN
        sta PKN
        jmp .year
.most   ldx #0
        lda PKN
        beq .z
.bit    inx
        lsr
        bne .bit
.z      ldy QI
        txa
        sta PKP,y
        inc QI
        cpy #1
        bcc .out
        inc QST                 ; QS_HEAD
.out    rts
PkHighs .byte H_POP+1, H_FUNDS+1

; PkTown: the bytes that are the town's.
        SUBROUTINE
PkTown  lda #0
        sta PKJ
        ldx #S_CHANCE
        jsr .kept
        ldx #S_LAND
        jsr StatRd
        sta PKN
        asl
        asl
        ldx #S_LEVEL
        sta QT
        jsr StatRd
        ora QT
        asl
        asl
        sta QT
        ldx #S_FOCUS
        jsr StatRd
        ora QT
        asl
        ldy DEBT                ; carry: bankrupt
        cpy #2
        adc #0
        jsr PkPut
        lda PKN                 ; the land's number, if it goes by one
        cmp #L_RANDOM
        bne .named
        ldx #S_LNUM
        jsr .kept
        jmp .year
.named  lda #0
        jsr PkPut
.year   lda YEAR
        jsr PkPut
        ldx #S_WON
        jsr .kept
        ldx #S_HISTN
        jsr StatRd
        asl
        asl
        asl
        sta QT
        ldx #S_FINAL            ; the final grade and 1, or 0 before it is given
        jsr StatRd
        tax
        bne .given
        ldx #8
.given  dex
        txa
        ora QT
        jsr PkPut
        lda PKP
        asl
        asl
        asl
        ora PKM
        asl
        asl
        sta QT
        ldx #S_TERM             ; and how long the game is: 0 for 25 years, 1 for 10, 2 for 99 and 3 for 50
        jsr StatRd
        eor #1
        ora QT
        jsr PkPut
        lda POP+1
        jsr PkPut
        lda POP
        jsr PkPut
        lda FUNDS+1
        jsr PkPut
        lda FUNDS
        jsr PkPut
        lda #1
        sta PKACC
        lda #0
        sta QI
        inc QST                 ; QS_GRADES
        rts
.kept   jsr StatRd              ; and into PkPut

; PkPut: A is the report's next byte.
PkPut   tax
        lda #RAM_REP
        sta lb
        lda PKJ
        inc PKJ
        sta lp
        lda #>STATS
        sta lp+1
        txa
        jmp LotWr

; PkGrades: the five grades of the fifth bar, then of the fifteenth, then of the
; last, three bits each. In a game of 10 years they are the third and the sixth.
; 7s for one that was not reached.
        SUBROUTINE
PkGrades
        ldx #S_HISTN
        jsr StatRd
        sta PKN
        ldx #S_TERM
        jsr StatRd
        cmp #1                  ; carry clear: 10 years
        lda QI
        bcs .long
        adc #3
.long   tax
        ldy PkStage,x
        bne .y
        ldy PKN                 ; the last
.y      dey
        sty PKY                 ; ($FF: no year has ended)
        lda #0
        sta QT2
.five   lda PKY
        cmp PKN
        lda #7
        bcs .put                ; not reached
        ldx QT2
        lda PkGrOf,x
        jsr PkYearRd
.put    jsr PkBits
        inc QT2
        lda QT2
        cmp #5
        bne .five
        inc QI
        lda QI
        cmp #3
        bcc .out
        lda #0                  ; three spare bits, to the end of a byte
        sta PKY
        jsr PkBits
        inc QST                 ; QS_YEARS
.out    rts
PkStage .byte 5, 15, 0, 3, 6, 0
PkGrOf  .byte H_GRADE, H_SUBJ+1, H_SUBJ+3, H_SUBJ+2, H_SUBJ       ; money, safety, health, learning, fun

; PkBits: the low three bits of A to the report.
PkBits  asl
        asl
        asl
        asl
        asl
        sta QT
        ldx #3
.b      asl QT
        rol PKACC
        bcc .same
        stx QCNT
        lda PKACC
        jsr PkPut
        lda #1
        sta PKACC
        ldx QCNT
.same   dex
        bne .b
        rts

; PkYear: the next year's three bytes: the people, the money and what happened.
        SUBROUTINE
PkYear  ldx #S_HISTN
        jsr StatRd
        cmp PKY
        beq .end
        lda #H_POP
        ldx PKP
        jsr .half
        lda #H_FUNDS
        ldx PKM
        jsr .half
        lda #H_FIRES            ; fires, 3 at most
        jsr PkYearRd
        cmp #3
        bcc .few
        lda #3
.few    asl
        asl
        sta QT
        lda #H_EVENTS           ; bits 0-1 the flood, 2-3 the windfall, 4 a loss, 5 in debt
        jsr PkYearRd
        sta QT2
        and #3
        ora QT
        asl
        asl
        asl
        asl
        sta QT                  ; the fires and the flood
        lda QT2
        and #$0C
        ora QT
        sta QT
        lda QT2
        and #$10
        beq .gain
        lda #2
.gain   ora QT
        sta QT
        lda QT2
        and #$20
        cmp #$20                ; carry: in debt
        lda QT
        adc #0
        inc PKY
        jmp .put
.end    ldx #0                  ; one more byte of 0: the last letter's spare bits come from it
        stx QI
        stx PKJ                 ; and the report is read from its start
        stx PKBITS
        stx PKP                 ; (no full stop in it)
        asl                     ; the years, x 4, and 25: the letters, with the #
        asl
        adc #25
        sta PKLEN
        lda #$40                ; the mark of a piece of any letters, before their count
        sta PKCAR
        inc QST                 ; QS_TEXT
        ldy PKY                 ; 17 + 3 x the years
        tya
        asl
        adc PKY
        adc #17
        sta lp
        lda #>STATS
        sta lp+1
        lda #RAM_REP
        sta lb
        lda #0
        jmp LotWr
.half   stx QCNT                ; number A of the year, halved X times
        sta PKN
        jsr PkYearRd
        sta QT
        ldx PKN
        inx
        txa
        jsr PkYearRd
        ldx QCNT
        beq .whole
.h      lsr
        ror QT
        dex
        bne .h
.whole  lda QT
.put    jmp PkPut

; PkYearRd: A = number A (years.inc's H_POP on) of year PKY. X, Y change.
PkYearRd
        tax
        ldy #RAM_SNAP
        cpx #H_BANK2
        bcc .one
        iny
.one    sty lb
        clc
        lda PkAt,x
        adc PKY
        sta lp
        lda #>STATS
        sta lp+1
        jmp LotRd
PkAt    .byte 0, H_YEARS, 2*H_YEARS, 3*H_YEARS, 4*H_YEARS, 5*H_YEARS, 6*H_YEARS, 7*H_YEARS
        .byte 0, H_YEARS, 2*H_YEARS, 3*H_YEARS, 4*H_YEARS, 5*H_YEARS, 6*H_YEARS

; ---------------------------------------------------------------- the message
; PkText: the next byte. After the address, which is whole bytes, come four
; bits of a mark, so every letter has its halves in two bytes.
        SUBROUTINE
PkText  ldx QI
        cpx #PK_HEAD
        bcs .text
        lda PkHead,x
        jmp .put
.text   txa
        sbc #PK_HEAD            ; carry is set
        bne .notlen
        lda PKLEN
        bne .letter
.notlen cmp #2
        bcc .hash
        beq .game
        cmp #3                  ; a code of the town's own has a full stop here
        bne .long
        ldy PKP
        bne .dot
.long   cmp PKLEN
        beq .bits
        bcc .bits
        sbc #1                  ; carry is set
        cmp PKLEN
        beq .last
        sbc PKLEN               ; filler, two bytes by turns: carry is set, and this is 1 for the first
        lsr
        lda #$EC
        bcs .put
        lda #$11
        bne .put
.last   lda #0                  ; four noughts end it
        beq .letter
.hash   lda #"#"
        bne .letter
.game   lda #"A"
        bne .letter
.dot    lda #"."
        bne .letter
.bits   lda #6                  ; six bits of the report
        sta QCNT
        lda #0
        sta QT
.bit    dec PKBITS
        bpl .have
        lda PKJ
        inc PKJ
        sta lp
        lda #>STATS
        sta lp+1
        lda #RAM_REP
        sta lb
        jsr LotRd
        sta PKBUF
        lda #7
        sta PKBITS
.have   asl PKBUF
        rol QT
        dec QCNT
        bne .bit
        ldx QT
        lda PkSafe,x
.letter tax
        lsr
        lsr
        lsr
        lsr
        ora PKCAR
        sta QT
        txa
        asl
        asl
        asl
        asl
        sta PKCAR
        lda QT
.put    tax
        lda QI
        jsr PkMsg
        txa
        jsr LotWr
        inc QI
        lda QI
        cmp #2*QR_BLOCK
        bcc .out
        lda #0
        sta QI
        sta QK
        inc QST                 ; QS_FIX
.out    rts

; PkMsg: lp and lb on byte A of the message. X stays.
PkMsg   sta lp
        lda #>STATS
        sta lp+1
        lda #RAM_MSG
        sta lb
        rts

; ---------------------------------------------------------------- the correction
; PkFix: one byte of the message into QEC, or, after a block's last, QEC to
; the RAM. Reed and Solomon's sum: what falls off the top, with the byte,
; times each number of QGen, is added in, all in the field of 256 numbers
; where adding is eor and multiplying is adding logarithms.
        SUBROUTINE
PkFix   ldx QI
        bne .on
        lda #0
        ldx #QR_EC-1
.c      sta QEC,x
        dex
        bpl .c
        ldx QI
.on     cpx #QR_BLOCK
        bcs .keep
        txa
        ldx QK
        beq .a
        adc #QR_BLOCK           ; carry is clear
.a      jsr PkMsg
        jsr LotRd
        inc QI
        eor QEC
        beq .shift
        tax
        lda QLog,x
        sta QT
        ldx #0
.r      lda QT
        clc
        adc QGen,x
        adc #0                  ; less 255, if it is over
        tay
        lda QExp,y
        cpx #QR_EC-1
        beq .top
        eor QEC+1,x
        sta QEC,x
        inx
        bne .r
.shift  ldx #0
.s      lda QEC+1,x
        sta QEC,x
        inx
        cpx #QR_EC-1
        bne .s
        lda #0
.top    sta QEC,x
        rts
.keep   lda QI                  ; QEC to the RAM, half of it a piece
        inc QI
        sec
        sbc #QR_BLOCK
        tax
        lda QEC,x
        sta QT
        txa
        ldx QK
        beq .b
        clc
        adc #QR_EC
.b      clc
        adc #2*QR_BLOCK
        jsr PkMsg
        lda QT
        jsr LotWr
        lda QI
        cmp #QR_BLOCK+QR_EC/2
        beq .out
        cmp #QR_BLOCK+QR_EC
        bne .keep
        lda #0
        sta QI
        inc QK
        lda QK
        cmp #2
        bcc .out
        lda #0                  ; the walk starts at the bottom right, going up
        sta QK
        sta QCNT
        sta QROW
        sta QS
        sta QDIR
        lda #QR_N-1
        sta QC
        inc QST                 ; QS_WALK
.out    rts

        PK_TABLE
        ALIGN 256
        QR_SUMS_TABLE

        ECHO "slice 10, the report:", [$F7F7 - *]d, "bytes free"
        ds [$F7F7 - *], $FF
        lda #SL_PACK            ; code.inc's HopTo comes in here, at the jmp
        sta curslice
        sta $3F
        jmp PackWork
