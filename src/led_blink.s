_start:
movz x4 #0x3f2 lsl #16
movz w1 #4 lsl #16
add x5 x4 #4
str w1 [x5]
loop:
movz w0 #1 lsl #16
add x6 x4 #0x1c
str w0 [x6]
movz x2 #64 lsl #16
delay1:
subs x2 x2 #1
b.ne delay1
movz w0 #1 lsl #16
add x7 x4 #0x28
str w0 [x7]
movz x2 #64 lsl #16
delay2:
subs x2 x2 #1
b.ne delay2
b loop
