; Seed's variables.
SSRC    ds 2                    ; the next of the starting world, in ROM
SLEFT   ds 1                    ; units still to do in this RAM bank: 32 lots each
SBANKS  ds 1                    ; banks still to do. 0: the kept numbers next. $40: the starter town. $FF: done
SCNT    ds 1
