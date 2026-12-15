
.syntax unified
.cpu cortex-m4
.thumb

.section .app_vectors, "a", %progbits
.balign 256

.extern _estack
.extern app_entry
.extern default_handler

.global app_vectors
.type app_vectors, %object

app_vectors:
    // initial stack pointer and reset vector
    .word _estack
    .word app_entry

    // exception vectors
    .word default_handler  // nmi
    .word default_handler  // hard fault
    .word default_handler  // mem manage
    .word default_handler  // bus fault
    .word default_handler  // usage fault

    .word 0
    .word 0
    .word 0
    .word 0

    .word default_handler  // svcall
    .word default_handler  // debug monitor

    .word 0

    .word default_handler  // pendsv
    .word default_handler  // systick

.size app_vectors, . - app_vectors
