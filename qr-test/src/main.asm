; The QR test: can a phone read a code drawn with sprites?
;
; Fire steps through four codes. Up and down make the white brighter and
; dimmer, because a glaring white can swell over the dark squares on a tube.
; A plain 4K cartridge. The codes are made by tools/qr.py.
;
; The fine codes are 45 squares across, a square one dot wide and two TV
; lines high. They are the two players, three copies of each side by side,
; with new shapes stored as the beam crosses: 48 dots, steady, every frame.
; The method is the 2600 scene's, many years old.
;
; The flickering code is 77 squares across, of the same size. Its 80 dots are
; ten strips. The copies stand further apart, so one frame draws strips 0, 2,
; 4, 6 and 8, and the next draws the five between them.

        processor 6502
        include "vcs.h"

FINE_LINES   = 90               ; 45 squares, two lines each
COARSE_ROWS  = 33
COARSE_LINES = 5
CODES        = 4
FLICK_ROWS   = 77               ; two lines each
WHITES       = 5
MARK_GAP     = 24               ; light lines between a fine code and its mark
MARK_LINES   = 6

        seg.u vars
        org $80
which   ds 1                    ; the code on show, 0 to 3
white   ds 1                    ; and how bright its light squares are
fire0   ds 1                    ; the button and the stick a frame ago
stick0  ds 1
line    ds 1
hold    ds 1
odd     ds 1                    ; counts frames: the flickering code's half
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

        lda #3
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

        inc odd
        lda which               ; where the players stand, and how far apart
        asl
        tay                     ; 0 and 2: the fine codes
        cpy #6
        bne .place
        lda odd
        and #1
        beq .place
        ldy #8                  ; the flickering code's other half
.place  sty hold
        ldx #0
        lda PlaceAt,y
        jsr Place
        ldy hold
        inx
        lda PlaceAt+1,y
        jsr Place
        sta WSYNC
        sta HMOVE
        ldy hold
        lda Copies,y
        sta NUSIZ0
        sta NUSIZ1
        lda PtrsAt,y            ; the strips' addresses
        bmi .wait37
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
        bcc Fine
        bne .flick
        jmp Coarse
.flick  jmp Flicker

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

        jmp Over

;--------------------------------------------------------------- the flickering code
FLICK_TOP = (192-FLICK_ROWS*2)/2
Flicker ldx #FLICK_TOP-1
.qtop   sta WSYNC
        dex
        bne .qtop
        ldy #FLICK_ROWS-1
        jmp .qloop
        align 256
        MAC FLICK_LINE          ; five strips, 16 dots apart, and an empty sixth
        sta WSYNC
        lda (ptr),y             ; 5
        sta GRP0                ; 8
        lda (ptr+2),y           ; 13
        sta GRP1                ; 16
        lda (ptr+4),y           ; 21
        sta GRP0                ; 24
        lda (ptr+8),y           ; 29
        tax                     ; 31
        lda (ptr+6),y           ; 36
        nop                     ; 38
        nop                     ; 40
        sta GRP1                ; 43, the third strip: 42 to 46 will do for both halves
        lda #0                  ; 45
        stx GRP0                ; 48, the fourth: 47 to 51
        nop                     ; 50
        nop                     ; 52
        sta GRP1                ; 55, the fifth: 53 to 57
        nop                     ; 57
        sta GRP0                ; 60, and nothing after it: 58 to 62
        ENDM
.qloop  FLICK_LINE
        FLICK_LINE
        dey                     ; 62
        bpl .qloop              ; 65
        IF (>.qloop) != (>*)
            ECHO "the flicker loop crosses a page"
            ERR
        ENDIF
        sta WSYNC
        lda #0
        sta GRP0
        sta GRP1
        sta GRP0
        ldx #192-FLICK_TOP-FLICK_ROWS*2
.qfoot  sta WSYNC
        dex
        bne .qfoot

Over    lda #2
        sta VBLANK
        ldx #31
.os     sta WSYNC
        dex
        bne .os
        jmp Frame

Whites  .byte $0E,$0C,$0A,$08,$06
Marks   .byte %10000000,%01000000
; For the fine code, the tougher one, the coarse one, and the two halves of the
; flickering one: the dots the players stand at (3 less, which Place adds), the
; copies, and the strips.
PlaceAt .byte 53,61, 53,61, 53,61, 37,53, 45,61
Copies  .byte 3,0, 3,0, 0,0, 6,0, 6
PtrsAt  .byte 0,0, 12,0, $80,0, 24,0, 36
Ptrs    .word Fine0,Fine1,Fine2,Fine3,Fine4,Fine5
        .word Tough0,Tough1,Tough2,Tough3,Tough4,Tough5
        .word Flick0,Flick2,Flick4,Flick6,Flick8,Flick8
        .word Flick1,Flick3,Flick5,Flick7,Flick9,Flick9

; Stand player X at dot A + 3, once HMOVE is struck.
        align 256
Place   sta WSYNC
        sec
.div    sbc #15
        bcs .div
        eor #7
        asl
        asl
        asl
        asl
        sta HMP0,x
        sta RESP0,x
        rts

        include "codes.inc"
        ECHO "QR test:", [$FFFA - *]d, "bytes free"

        org $FFFA
        .word Start,Start,Start
