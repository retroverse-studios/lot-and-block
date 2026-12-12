; The rooms, in room-number order. The kit starts in room 0.
RoomSlice  .byte SL_MENU, SL_BLOCK
RoomInitLo .byte <(SeedInit-1), <(BlockInit-1)
RoomInitHi .byte >(SeedInit-1), >(BlockInit-1)
RoomWorkLo .byte <(SeedWork-1), <(BlockWork-1)
RoomWorkHi .byte >(SeedWork-1), >(BlockWork-1)
RoomKernLo .byte 0, 0
RoomKernHi .byte 0, 0
