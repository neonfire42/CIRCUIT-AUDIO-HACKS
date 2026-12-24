.syntax unified
.thumb
.cpu cortex-m7
.text
.macro call addr
 ldr r3, =\addr
 blx r3
.endm
.thumb_func
entry:
 push {r0-r2,r4-r7,lr}
 cmp r0,#0
 bne pass
 ldr r4,[r1]
 ldr r5,[r1,#4]
 cmp r5,#96
 bne pass
 ldrb r3,[r4]
 cmp r3,#240
 bne pass
 ldrb r3,[r4,#1]
 cmp r3,#125
 bne pass
 ldrb r3,[r4,#2]
 cmp r3,#67
 bne pass
 ldrb r3,[r4,#3]
 cmp r3,#65
 bne pass
 ldrb r3,[r4,#95]
 cmp r3,#247
 bne pass
 ldrb r5,[r4,#4]
 cmp r5,#67
 bls handle
pass:
 pop.w {r0-r2,r4-r7,lr}
 push.w {r4-r8,lr}
 ldr r3,=0x0801eb35
 bx r3
handle:
 mov r6,r0
 movs r7,#6
 sub sp,#16
 ldr r0,=0x2000030c
 ldr r0,[r0]
 adds r0,#12
 str r0,[sp]
 call 0x08021065
 movs r0,#0
 cmp r5,#66
 beq spi
 cmp r5,#67
 beq clock
 cmp r5,#65
 beq probe
 cmp r5,#64
 bne read
 ldr r1,=0x80000000
 movw r2,#0x33f0
 call 0x080292f9
 b ok
read:
 movw r1,#0x33f0
 call 0x08029345
 lsrs r0,r0,#8
 cmp r0,#16
 bne wait
 lsls r5,r5,#4
 add.w r5,r5,#0x3400
 movs r7,#6
loop:
 movs r0,#0
 mov r1,r5
 call 0x08029345
 adds r5,#1
 lsrs r0,r0,#16
 .rept 3
 and r1,r0,#127
 strb r1,[r4,r7]
 adds r7,#1
 lsrs r0,r0,#7
 .endr
 cmp r7,#54
 blo loop
 b ok
spi:
 ldr r3,=0x40003800
 ldr r0,[r3]
 b encode
clock:
 ldr r3,=0x40023808
 ldr r0,[r3]
 b encode
probe:
 ldr r3,=0xe0001000
 ldr r1,[r3]
 tst r1,#1
 beq wait
 ldr r1,[r3,#4]
 str r1,[sp,#12]
 movs r5,#44
again:
 movs r0,#0
 movw r1,#0x33f0
 call 0x08029345
 subs r5,#1
 bne again
 ldr r3,=0xe0001004
 ldr r0,[r3]
 ldr r1,[sp,#12]
 subs r0,r0,r1
 beq wait
encode:
 .rept 5
 and r1,r0,#127
 strb r1,[r4,r7]
 adds r7,#1
 lsrs r0,r0,#7
 .endr
ok:
 movs r5,#0
 b reply
wait:
 movs r5,#1
reply:
 mov r0,sp
 call 0x08029029
 strb r5,[r4,#5]
 movs r0,#66
 strb r0,[r4,#3]
 movs r0,#247
 strb r0,[r4,r7]
 str r4,[sp,#4]
 adds r7,#1
 str r7,[sp,#8]
 ldr r0,=0x200069f4
 ldr r0,[r0]
 movs r1,#1
 lsls r1,r6
 add r2,sp,#4
 call 0x08020c91
 add sp,#16
 pop {r0-r2,r4-r7,pc}
.ltorg
