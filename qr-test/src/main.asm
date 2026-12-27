; The QR test: can a phone read a code drawn with sprites?
;
; Fire steps through three codes. Up and down make the white brighter and
; dimmer, because a glaring white can swell over the dark squares on a tube.
; A plain 4K cartridge. The codes are made by tools/qr.py.
;
; The fine codes are 45 squares across, a square one dot wide and two TV
; lines high. They are the two players, three copies of each side by side,
; with new shapes stored as the beam crosses: 48 dots, steady, every frame.
; The method is the 2600 scene's, many years old.

        processor 6502
        include "vcs.h"

FINE_LINES   = 90               ; 45 squares, two lines each
COARSE_ROWS  = 33
COARSE_LINES = 5
CODES        = 3
WHITES       = 5
MARK_GAP     = 24               ; light lines between a fine code and its mark
MARK_LINES   = 6

        seg.u vars
        org $80
which   ds 1                    ; the code on show, 0 to 2
white   ds 1                    ; and how bright its light squares are
fire0   ds 1                    ; the button and the stick a frame ago
stick0  ds 1
line    ds 1
hold    ds 1
ptr     ds 12                   ; the fine code's six strips

        seg code
        org $F000

Start   sei
        cld
        ldx #0
        txa
.clear  dex
        txs
        pha
        bne .clear
        lda #$80
        sta fire0
        lda #$F0
        sta stick0

; The players, side by side in the middle: 48 dots from dot 56.
        sta WSYNC
        ldx #6                  ; 2
.wait   dex                     ; 5 a turn, less 1: 29
        bne .wait               ; 31
        nop                     ; 33
        nop                     ; 35
        nop                     ; 37
        sta RESP0               ; 40
        sta RESP1               ; 43
        lda #$10
        sta HMP0
        lda #$20
        sta HMP1
        sta WSYNC
        sta HMOVE
        lda #3                  ; three copies of each, close together
        sta NUSIZ0
        sta NUSIZ1
        sta VDELP0
        sta VDELP1

Frame   lda #2
        sta VSYNC
        sta WSYNC
        sta WSYNC
        sta WSYNC
        lda #0
        sta VSYNC
        lda #43                 ; 37 lines
        sta TIM64T

; The button: the next code.
        lda INPT4
        and #$80
        cmp fire0
        sta fire0
        beq .nofire
        cmp #0
        bne .nofire
        ldx which
        inx
        cpx #CODES
        bcc .set
        ldx #0
.set    stx which
.nofire
; The stick: up is brighter, down is dimmer.
        lda SWCHA
        and #$30
        cmp stick0
        sta stick0
        beq .nostick
        ldx white
        cmp #$20                ; up is bit 4, and 0 when pushed
        bne .notup
        dex
        bpl .setw
.notup  cmp #$10
        bne .nostick
        ldx white
        inx
        cpx #WHITES
        bcs .nostick
.setw   stx white
.nostick
        ldx white
        lda Whites,x
        sta COLUBK
        lda #0
        sta COLUP0
        sta COLUP1
        sta COLUPF
        sta CTRLPF

        ldx which               ; the six strips' addresses
        cpx #2
        beq .wait37
        lda PtrsAt,x
        tay
        ldx #0
.ptrs   lda Ptrs,y
        sta ptr,x
        iny
        inx
        cpx #12
        bne .ptrs

.wait37 lda INTIM
        bne .wait37
        sta WSYNC
        sta VBLANK              ; A is 0: the picture is on

        lda which
        cmp #2
        bne Fine
        jmp Coarse

;--------------------------------------------------------------- a fine code
FINE_TOP = (192-FINE_LINES)/2
Fine    ldx #FINE_TOP-1
.top    sta WSYNC
        dex
        bne .top
        lda #FINE_LINES-1
        sta line
        jmp .loop               ; the loop is in one page
        align 256
.loop   ldy line                ; 60
        lda (ptr),y             ; 65
        sta GRP0                ; 68, waits: VDELP0
        sta WSYNC
        lda (ptr+2),y           ; 5
        sta GRP1                ; 8, and the first strip shows
        lda (ptr+4),y           ; 13
        sta GRP0                ; 16, and the second
        lda (ptr+6),y           ; 21
        sta hold                ; 24
        lda (ptr+8),y           ; 29
        tax                     ; 31
        lda (ptr+10),y          ; 36
        tay                     ; 38
        lda hold                ; 41
        sta GRP1                ; 44, the third
        stx GRP0                ; 47, the fourth
        sty GRP1                ; 50, the fifth
        sta GRP0                ; 53, the sixth
        dec line                ; 58
        bpl .loop               ; 61
        IF (>.loop) != (>*)
            ECHO "the fine loop crosses a page"
            ERR
        ENDIF
        sta WSYNC
        lda #0
        sta GRP0
        sta GRP1
        sta GRP0

        ldx #MARK_GAP
.gap    sta WSYNC
        dex
        bne .gap
        lda #1                  ; mirrored: one bar in the middle for the first code,
        sta CTRLPF              ; and two for the second
        ldx which
        lda Marks,x
        sta PF2
        ldx #MARK_LINES
.mark   sta WSYNC
        dex
        bne .mark
        stx PF2
        ldx #192-FINE_TOP-FINE_LINES-MARK_GAP-MARK_LINES
.foot   sta WSYNC
        dex
        bne .foot
        jmp Over

;--------------------------------------------------------------- the coarse code
COARSE_TOP = (192-COARSE_ROWS*COARSE_LINES)/2
Coarse  ldx #COARSE_TOP-1
.ctop   sta WSYNC
        dex
        bne .ctop
        lda #COARSE_LINES
        sta line
        ldy #COARSE_ROWS-1
        jmp .cloop
        align 256
.cloop  sta WSYNC
        lda Coarse0,y           ; 4
        sta PF0                 ; 7
        lda Coarse1,y           ; 11
        sta PF1                 ; 14
        lda Coarse2,y           ; 18
        sta PF2                 ; 21
        nop                     ; 23
        lda Coarse3,y           ; 27
        sta PF0                 ; 30, for the right half
        nop                     ; 32
        lda Coarse4,y           ; 36
        sta PF1                 ; 39
        nop                     ; 41
        nop                     ; 43
        lda Coarse5,y           ; 47
        sta PF2                 ; 50
        dec line                ; 55
        bne .cloop              ; 58
        lda #COARSE_LINES       ; 59
        sta line                ; 62
        dey                     ; 64
        bpl .cloop              ; 67
        sta WSYNC
        lda #0
        sta PF0
        sta PF1
        sta PF2
        ldx #192-COARSE_TOP-COARSE_ROWS*COARSE_LINES
.cfoot  sta WSYNC
        dex
        bne .cfoot

Over    lda #2
        sta VBLANK
        ldx #31
.os     sta WSYNC
        dex
        bne .os
        jmp Frame

Whites  .byte $0E,$0C,$0A,$08,$06
Marks   .byte %10000000,%01000000
PtrsAt  .byte 0,12
Ptrs    .word Fine0,Fine1,Fine2,Fine3,Fine4,Fine5
        .word Tough0,Tough1,Tough2,Tough3,Tough4,Tough5

        include "codes.inc"
        ECHO "QR test:", [$FFFA - *]d, "bytes free"

        org $FFFA
        .word Start,Start,Start
