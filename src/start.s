.syntax unified
.arm
.section .boot,"ax"
.global _start
_start:
 b init
 .space 200
init:
 mov sp,#0x03000000
 add sp,sp,#0x7f00
 ldr r0,=__zero_start
 ldr r1,=__zero_end
 mov r2,#0
1:
 str r2,[r0],#4
 cmp r0,r1
 blo 1b
 ldr r0,=__fast_start
 ldr r1,=__fast_end
2:
 str r2,[r0],#4
 cmp r0,r1
 blo 2b
 ldr r0,=__savecode_src
 ldr r1,=__savecode_start
 ldr r2,=__savecode_end
3:
 cmp r1,r2
 ldrlo r3,[r0],#4
 strlo r3,[r1],#4
 blo 3b
 ldr r0,=game
 bx r0
.section .rodata
.balign 4
.global audioBank
audioBank:
.incbin "audio.bin"

// BIOS dispatches IRQ functions in ARM state. Tail-call the Thumb code
// and return with BX LR into the BIOS register restore sequence.
.section .text
.arm
.balign 4
.global audioIRQ103
.type audioIRQ103,%function
audioIRQ103:
 ldr r0,=audioTick103
 bx r0
.ltorg

// DRED06 reader and IRQ code. Copied by init with the rest of .savecode.
.syntax unified
.cpu arm7tdmi
.section .savecode.red6,"ax",%progbits
.balign 4
.global redKernel
.thumb
redKernel:
 ldrb r0,[r0]
 bx lr
.org redKernel+4
 cmp r2,#0
 beq 2f
1: ldrb r3,[r0]
 strb r3,[r1]
 adds r0,#1
 adds r1,#1
 subs r2,#1
 bne 1b
2: bx lr
.org redKernel+24
 push {r4}
1: ldrb r3,[r0]
 ldrb r4,[r1]
 cmp r3,r4
 bne 2f
 adds r0,#1
 adds r1,#1
 subs r2,#1
 bne 1b
 movs r0,#0
 pop {r4}
 bx lr
2: lsls r0,r2,#8
 orrs r0,r3
 pop {r4}
 bx lr
.org redKernel+56
 push {r4}
 ldr r4,3f
 cmp r1,#0
 beq 2f
1: ldrb r3,[r0]
 eors r2,r3
 muls r2,r4
 adds r0,#1
 subs r1,#1
 bne 1b
2: movs r0,r2
 pop {r4}
 bx lr
.balign 4
3: .word 16777619
.org redKernel+92
.arm
 // GBA BIOS IRQ entry. Handle Timer 2 alone, leave other IRQs to the game.
 mov r0,#0x04000000
 add r0,r0,#0x200
 ldrh r1,[r0,#2]
 tst r1,#0x20
 beq 2f
 mov r1,#0x20
 strh r1,[r0,#2]
 adr r0,tick
 ldr r1,[r0]
 cmp r1,#0
 subne r1,r1,#1
 strne r1,[r0]
 bx lr
2: ldr r0,chain
 cmp r0,#0
 bxne r0
 bx lr
.org redKernel+160
 mrs r0,cpsr
 bx lr
.org redKernel+184
tick: .word 0
chain: .word 0

.global redKernelEnd
redKernelEnd:
