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
