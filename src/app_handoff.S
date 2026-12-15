.syntax unified
.cpu cortex-m4
.thumb

.section .text.launch_application, "ax", %progbits
.global launch_application
.type launch_application, %function
.thumb_func

launch_application:
    ldr r1, [r0, #0]
    ldr r2, [r0, #4]
    msr msp, r1
    bx r2

.size launch_application, . - launch_application