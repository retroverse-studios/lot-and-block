; The rooms, in room-number order. The kit starts in room 0, the title screen.
; Room 3, the code's page, is never started by the kit: years.inc and code.inc
; change the room themselves, so that the town's variables stay in place.
RoomSlice  .byte SL_MENU, SL_SEED, SL_BLOCK, SL_CODE
RoomInitLo .byte <(TitleInit-1), <(SeedInit-1), <(BlockInit-1), <(CodeWork-1)
RoomInitHi .byte >(TitleInit-1), >(SeedInit-1), >(BlockInit-1), >(CodeWork-1)
RoomWorkLo .byte <(TitleWork-1), <(SeedWork-1), <(BlockWork-1), <(CodeWork-1)
RoomWorkHi .byte >(TitleWork-1), >(SeedWork-1), >(BlockWork-1), >(CodeWork-1)
RoomKernLo .byte <(TitleKernel-1), 0, 0, <(CodeKernel-1)
RoomKernHi .byte >(TitleKernel-1), 0, 0, >(CodeKernel-1)
