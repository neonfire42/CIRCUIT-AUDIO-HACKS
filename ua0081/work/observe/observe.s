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
 cmp r5,#77
 beq handle
pass:
 pop.w {r0-r2,r4-r7,lr}
 push.w {r4-r8,lr}
 ldr r3,=0x0801eb35
 bx r3
handle:
 mov r6,r0
 movs r7,#6
 sub sp,#16

 ldr r5,=0x20002b40
 ldr r0,[r5]
 bl put
 ldr r0,[r5,#4]
 bl put
 ldr r0,[r5,#8]
 bl put
 mrs r0,msp
 bl put
 mrs r0,psp
 bl put
 ldr r5,=0x2000081c
 ldr r0,[r5]
 bl put
 ldr r5,=0x20044e60
 movs r6,#7
region:
 movs r0,#0
 movs r2,#64
fingerprint:
 ldr r1,[r5],#4
 eor r0,r1,r0,ror #5
 subs r2,#1
 bne fingerprint
 bl put
 subs r6,#1
 bne region
 movs r0,#0
 strb r0,[r4,#5]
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
put:
 movs r3,#5
digits:
 and r1,r0,#127
 strb r1,[r4,r7]
 adds r7,#1
 lsrs r0,r0,#7
 subs r3,#1
 bne digits
 bx lr
.ltorg
