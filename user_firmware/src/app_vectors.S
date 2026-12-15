.syntax unified
.cpu cortex-m4
.thumb

.extern _estack
.extern app_startup

.global app_entry
.type app_entry, %function
.thumb_func

.section .text.app_entry, "ax", %progbits

app_entry:
    ldr r0, =_estack

    msr msp, r0

    b app_startup

.size app_entry, . - app_entry