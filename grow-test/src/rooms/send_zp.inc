; The variables of the page that sends the town to a phone (code.inc, pack.inc).
; The town waits underneath with its own in place, so these are bytes that
; are free while a chart is up: the queue and what goes with it, the kit's
; scratch, and a few more. CdGo puts right what the block's room needs.
QST     = mb                    ; what is being done: QS_COPY on
QI      = t0                    ; how far it has got
QK      = pSL                   ; the byte of the code, 0 to 195, or the block of the message
QB      = pSL+1                 ; its bits, as they go
QROW    = pSH                   ; the walk: the row of squares, from the bottom,
QS      = pSH+1                 ; 0 the right of its two columns, 1 the left,
QDIR    = pDL                   ; 0 up, 1 down,
QC      = pDL+1                 ; and which the right one is
QLINE   = pDH                   ; the kernel's
QHOLD   = pDH+1
QF0     = tbuf+1                ; 2 bytes: where the right column's fixed squares are listed,
QF1     = tbuf+3                ; and the left one's,
QM0     = tbuf+5                ; and the dots of each in its strip. (tbuf itself is MapRows')
QM1     = tbuf+6
QTURN   = tbuf+7                ; the high byte of BLINK, for the pages that turn by themselves
QR0     = DIG                   ; 2 bytes: where the right column is in the picture, to write,
QR1     = DIG+2                 ; and the left one
QTO     = SND                   ; where to go from here: 0 the town, 1 the report card, 2 the charts, 3 the final grade
QT      = tptr                  ; short-lived
QT2     = tptr+1
QCNT    = tlen
QEC     = DX                    ; the 20 bytes that correct a block, while they are worked out
        IF J1 != QEC + QR_EC - 1
            ECHO "QEC takes the bytes from DX to J1, which should be QR_EC of them"
            ERR
        ENDIF
; pack.inc's own, over QEC's: it is done with them before that begins
PKP     = QEC                   ; halvings of the people, and of the money
PKM     = QEC+1
PKJ     = QEC+2                 ; the next byte of the report
PKY     = QEC+3                 ; a year
PKACC   = QEC+4                 ; bits on their way to a byte. The 1 put in first comes out when it is full
PKBUF   = QEC+5                 ; the report's byte being read, a bit at a time,
PKBITS  = QEC+6                 ; and the bits left in it
PKCAR   = QEC+7                 ; the low half of the last letter, at the top of the byte
PKLEN   = QEC+8                 ; letters after the address, with the #
PKN     = QEC+9                 ; a count

QS_COPY = 0                     ; the kernel and the empty code to the RAM (code.inc)
QS_MOST = 1                     ; the largest of the people and the money (pack.inc, to QS_FIX)
QS_HEAD = 2                     ; the report's bytes: the town,
QS_GRADES = 3                   ; three years' grades,
QS_YEARS = 4                    ; and the years
QS_TEXT = 5                     ; the message
QS_FIX  = 6                     ; its correction
QS_WALK = 7                     ; the message's squares, a byte at a time (code.inc)
QS_DONE = 8
QS_LEAVE = 9
; The town's own codes come after the report's (city.inc):
QS_CITY = 10                    ; the town is packed. The code before stays on show
QS_PART = 11                    ; one code's share of it is where the report was, and then QS_TEXT
QS_WORDS = 12                   ; the line of text: the first step of every page but the first
; Two RAM banks of the world have room after their lots:
RAM_MSG = 2                     ; the message, 156 bytes, and its correction, 40
RAM_REP = 3                     ; the report, 17 bytes and 3 a year, or one of the town's codes, 94 and 1,
CT_CHANCES = $80                ; and from here on the chances of the town's questions
RAM_CITY = 4                    ; and five of them the packed town, 256 bytes each

; city.inc's own, over QEC's as pack.inc's are
CTSTEP  = QEC                   ; the next question's kind
CTX     = QEC+1                 ; the lot
CTY     = QEC+2
CTCOL   = QEC+3                 ; its column in its block
CTLOT   = QEC+4                 ; what is on it,
CTK     = QEC+5                 ; its kind,
CTLEFT  = QEC+6                 ; and what is to the left and above (CtSides)
CTUP    = QEC+7
CTNEAR  = QEC+8
CTLOW   = QEC+9                 ; the coder's low end,
CTRNG   = QEC+10                ; its range,
CTACC   = QEC+11                ; and the bits on their way to a byte, after a 1
CTNLO   = QEC+12                ; the bytes that are out
CTNHI   = QEC+13
CTCHK   = QEC+14                ; the check on the lots
CTFULL  = QEC+15                ; the last eight blocks' answers
CTQ     = QEC+16                ; the question, and its answer
CTYES   = QEC+17
CTCH    = QEC+18                ; its chance
CTM     = QEC+19
; and for one code (CtPart), clear of pack.inc's PKP to PKLEN
CPJ     = QEC+10                ; the bytes written
CPN     = QEC+11                ; and left
CPLO    = QEC+12                ; where the next one is
CPHI    = QEC+13
CT_WORD_TICKS = 34              ; timer ticks for half the line of text, and for a piece of a code: 30.4 and 21.4 at most, measured
CT_PART_TICKS = 25
