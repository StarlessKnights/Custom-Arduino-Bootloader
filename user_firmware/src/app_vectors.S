.syntax unified
.cpu cortex-m4
.thumb

.section .app_vectors, "a", %progbits
.balign 256

.extern app_entry
.extern default_handler
.extern _estack

    .word _estack
    .word app_entry + 1
    .word default_handler + 1
    .word default_handler + 1
