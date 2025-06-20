movz w4, #4096
movz w6, #0
movk w6, 0x3f20, lsl #16
str w4, [w6]

top:
movz w5, #16
ldr w7, #0x3f20001c
str w5, [w7]

movz w5, #1024

movz w10, #100 lsl #16
loop1:
cmp w10, #2
b.le exit1
sub w10, w10, #1
b loop1

exit1:
movz w4, #1
str w4, [w6,#4]

movz w5, #1024
ldr w7, #0x3f20001c
str w5, [w7]

movz w5, #16
ldr w7, #0x3f200028
str w5, [w7]

movz w10, #100, lsl #16
loop2:
cmp w10, #2
b.le exit2
sub w10, w10, #1
b loop2

exit2:
b top

hang:
b hang
