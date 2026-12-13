; Seed's variables.
SLEFT   ds 1                    ; units still to do in this RAM bank: 32 lots each
SBANKS  ds 1                    ; banks still to clear. 0: the land, then the kept numbers. $40: the starter town. $FF: done
SCNT    ds 1
RLO     ds 1                    ; chance, 16 bits
RHI     ds 1
PH      ds 1                    ; drawing the land: 1 what it has, 2 woods, 3 lakes, 4 rivers, 5 done
PCL     ds 1                    ; clumps of woods still to draw
PLK     ds 1                    ; lakes still to draw
PSZ     ds 1                    ; what to add to a lake's size
PRIV    ds 1                    ; the rivers: a bit each, and bit 4 for wide ones
GX      ds 1                    ; where the next lot is drawn
GY      ds 1
GN      ds 1                    ; trees left in this clump, or rows left in this lake
RUNN    ds 1                    ; lots left in this row of a lake
LCX     ds 1                    ; a lake: its middle, its size, and the next row, from 0
LCY     ds 1
LR      ds 1
LDY     ds 1
RBIT    ds 1                    ; the next river to look at, 0 to 3
RVER    ds 1                    ; the one being drawn: 0 down the world, 2 across it
RP      ds 1                    ; where it is, across its own way,
RT      ds 1                    ; how far along,
RLEFT   ds 1                    ; and how far still to go
RMIN    ds 1                    ; the band it wanders in
RMAX    ds 1
