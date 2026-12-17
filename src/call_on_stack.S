.syntax unified
.cpu cortex-m4
.thumb

// uint32_t call_on_stack(void* arg, uint32_t (*fn)(void*), void* stack_top)
// Runs fn(arg) with SP pointed at stack_top (8-byte aligned), then restores SP.
// The framework's main stack is only 1 KB, too small for signature verification.
.section .text.call_on_stack, "ax", %progbits
.global call_on_stack
.type call_on_stack, %function
.thumb_func

call_on_stack:
    push {r4, lr}
    mov r4, sp
    mov sp, r2
    blx r1
    mov sp, r4
    pop {r4, pc}

.size call_on_stack, . - call_on_stack
