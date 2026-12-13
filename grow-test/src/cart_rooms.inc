; The rooms, in room-number order. The kit starts in room 0, the title screen.
RoomSlice  .byte SL_MENU, SL_SEED, SL_BLOCK
RoomInitLo .byte <(TitleInit-1), <(SeedInit-1), <(BlockInit-1)
RoomInitHi .byte >(TitleInit-1), >(SeedInit-1), >(BlockInit-1)
RoomWorkLo .byte <(TitleWork-1), <(SeedWork-1), <(BlockWork-1)
RoomWorkHi .byte >(TitleWork-1), >(SeedWork-1), >(BlockWork-1)
RoomKernLo .byte 0, 0, 0
RoomKernHi .byte 0, 0, 0
