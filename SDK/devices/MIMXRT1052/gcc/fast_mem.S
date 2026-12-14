/*
 * Fast ARMv7E-M (Cortex-M7) Thumb-2 burst implementations of memcpy, memmove,
 * memset and ARM AEABI __aeabi_mem* helpers for GNU arm-none-eabi-gcc builds.
 *
 * Replaces newlib-nano's 1-byte-at-a-time loops (--specs=nano.specs), which
 * severely throttle uncached external SDRAM transfers (especially emWin's
 * 768 KB WM_MULTIBUF _CopyBuffer flips in non-cacheable LCD VRAM).
 *
 * Uses 32-byte (8-word) LDMIA/STMIA bursts (matching Cortex-M7 AXI4 bursts)
 * for 4-byte aligned transfers, 4-byte LDR/STR for mutually unaligned transfers,
 * and 1-byte tails. Never touches FPU registers (safe in ISRs).
 */

    .syntax unified
    .cpu cortex-m7
    .thumb

/* ========================================================================= */
/*  memcpy / __aeabi_memcpy / __aeabi_memcpy4 / __aeabi_memcpy8              */
/*  void *memcpy(void *dst, const void *src, size_t n)                       */
/* ========================================================================= */
    .section .text.memcpy, "ax", %progbits
    .align 3
    .global memcpy
    .global __aeabi_memcpy
    .global __aeabi_memcpy4
    .global __aeabi_memcpy8
    .type memcpy, %function
    .type __aeabi_memcpy, %function
    .type __aeabi_memcpy4, %function
    .type __aeabi_memcpy8, %function
    .thumb_func
__aeabi_memcpy:
__aeabi_memcpy4:
__aeabi_memcpy8:
memcpy:
    mov     ip, r0                      /* Save original dst for return value */
    cmp     r2, #4
    blo     .L_memcpy_bytes

    /* Check if dst and src share the same low-2-bit alignment */
    eors    r3, r0, r1
    tst     r3, #3
    bne     .L_memcpy_unaligned

    /* Align both dst and src to 4 bytes (0..3 bytes; r2 >= 4 guarantees no underflow) */
    tst     r0, #3
    beq     .L_memcpy_aligned
.L_memcpy_align_loop:
    ldrb    r3, [r1], #1
    strb    r3, [r0], #1
    subs    r2, r2, #1
    tst     r0, #3
    bne     .L_memcpy_align_loop

.L_memcpy_aligned:
    cmp     r2, #32
    blo     .L_memcpy_words

    /* 32-byte (8-word) AXI burst loop */
    push    {r4-r10, lr}
    subs    r2, r2, #32
.L_memcpy_32_loop:
    ldmia   r1!, {r3-r10}
    stmia   r0!, {r3-r10}
    subs    r2, r2, #32
    bhs     .L_memcpy_32_loop
    adds    r2, r2, #32
    pop     {r4-r10, lr}

.L_memcpy_words:
    subs    r2, r2, #4
    blo     .L_memcpy_words_done
.L_memcpy_word_loop:
    ldr     r3, [r1], #4
    str     r3, [r0], #4
    subs    r2, r2, #4
    bhs     .L_memcpy_word_loop
.L_memcpy_words_done:
    adds    r2, r2, #4

.L_memcpy_bytes:
    cbz     r2, .L_memcpy_ret
.L_memcpy_byte_loop:
    ldrb    r3, [r1], #1
    strb    r3, [r0], #1
    subs    r2, r2, #1
    bne     .L_memcpy_byte_loop
.L_memcpy_ret:
    mov     r0, ip
    bx      lr

    /* Mutually unaligned path: align dst to 4 bytes, then 4-byte LDR/STR
     * (Cortex-M7 hardware handles unaligned single LDR on Normal memory). */
.L_memcpy_unaligned:
    tst     r0, #3
    beq     .L_memcpy_words
.L_memcpy_unaligned_pre:
    ldrb    r3, [r1], #1
    strb    r3, [r0], #1
    subs    r2, r2, #1
    tst     r0, #3
    bne     .L_memcpy_unaligned_pre
    b       .L_memcpy_words
    .size memcpy, . - memcpy

/* ========================================================================= */
/*  memmove / __aeabi_memmove / __aeabi_memmove4 / __aeabi_memmove8          */
/*  void *memmove(void *dst, const void *src, size_t n)                      */
/* ========================================================================= */
    .section .text.memmove, "ax", %progbits
    .align 3
    .global memmove
    .global __aeabi_memmove
    .global __aeabi_memmove4
    .global __aeabi_memmove8
    .type memmove, %function
    .type __aeabi_memmove, %function
    .type __aeabi_memmove4, %function
    .type __aeabi_memmove8, %function
    .thumb_func
__aeabi_memmove:
__aeabi_memmove4:
__aeabi_memmove8:
memmove:
    cmp     r0, r1
    beq     .L_memmove_noop
    cbz     r2, .L_memmove_noop

    /* Forward copy is safe whenever unsigned (dst - src) >= n */
    subs    r3, r0, r1
    cmp     r3, r2
    bhs     memcpy

    /* Overlapping backward copy: dst > src && dst < src + n */
    mov     ip, r0
    add     r0, r0, r2
    add     r1, r1, r2

    cmp     r2, #4
    blo     .L_memmove_back_bytes

    eors    r3, r0, r1
    tst     r3, #3
    bne     .L_memmove_back_unaligned

    /* Align end pointers down to 4 bytes */
    tst     r0, #3
    beq     .L_memmove_back_aligned
.L_memmove_back_align_loop:
    ldrb    r3, [r1, #-1]!
    strb    r3, [r0, #-1]!
    subs    r2, r2, #1
    tst     r0, #3
    bne     .L_memmove_back_align_loop

.L_memmove_back_aligned:
    cmp     r2, #32
    blo     .L_memmove_back_words

    push    {r4-r10, lr}
    subs    r2, r2, #32
.L_memmove_back_32_loop:
    ldmdb   r1!, {r3-r10}
    stmdb   r0!, {r3-r10}
    subs    r2, r2, #32
    bhs     .L_memmove_back_32_loop
    adds    r2, r2, #32
    pop     {r4-r10, lr}

.L_memmove_back_words:
    subs    r2, r2, #4
    blo     .L_memmove_back_words_done
.L_memmove_back_word_loop:
    ldr     r3, [r1, #-4]!
    str     r3, [r0, #-4]!
    subs    r2, r2, #4
    bhs     .L_memmove_back_word_loop
.L_memmove_back_words_done:
    adds    r2, r2, #4

.L_memmove_back_bytes:
    cbz     r2, .L_memmove_back_ret
.L_memmove_back_byte_loop:
    ldrb    r3, [r1, #-1]!
    strb    r3, [r0, #-1]!
    subs    r2, r2, #1
    bne     .L_memmove_back_byte_loop
.L_memmove_back_ret:
    mov     r0, ip
.L_memmove_noop:
    bx      lr

.L_memmove_back_unaligned:
    tst     r0, #3
    beq     .L_memmove_back_words
.L_memmove_back_unaligned_pre:
    ldrb    r3, [r1, #-1]!
    strb    r3, [r0, #-1]!
    subs    r2, r2, #1
    tst     r0, #3
    bne     .L_memmove_back_unaligned_pre
    b       .L_memmove_back_words
    .size memmove, . - memmove

/* ========================================================================= */
/*  __aeabi_memclr* / __aeabi_memset* / memset                               */
/*  Note: __aeabi_memset(dst, n, c) has r1=n, r2=c (swapped vs C memset!)    */
/* ========================================================================= */
    .section .text.memset, "ax", %progbits
    .align 3
    .global __aeabi_memclr
    .global __aeabi_memclr4
    .global __aeabi_memclr8
    .type __aeabi_memclr, %function
    .type __aeabi_memclr4, %function
    .type __aeabi_memclr8, %function
    .thumb_func
__aeabi_memclr:
__aeabi_memclr4:
__aeabi_memclr8:
    mov     r2, r1
    movs    r1, #0
    b       memset
    .size __aeabi_memclr, . - __aeabi_memclr

    .align 2
    .global __aeabi_memset
    .global __aeabi_memset4
    .global __aeabi_memset8
    .type __aeabi_memset, %function
    .type __aeabi_memset4, %function
    .type __aeabi_memset8, %function
    .thumb_func
__aeabi_memset:
__aeabi_memset4:
__aeabi_memset8:
    mov     r3, r1
    mov     r1, r2
    mov     r2, r3
    /* Fall through to memset(r0=dst, r1=c, r2=n) */

    .global memset
    .type memset, %function
    .thumb_func
memset:
    mov     ip, r0                      /* Save original dst for return value */
    uxtb    r1, r1
    cmp     r2, #4
    blo     .L_memset_bytes

    /* Align dst to 4 bytes (0..3 bytes; r2 >= 4 guarantees no underflow) */
    tst     r0, #3
    beq     .L_memset_aligned
.L_memset_align_loop:
    strb    r1, [r0], #1
    subs    r2, r2, #1
    tst     r0, #3
    bne     .L_memset_align_loop

.L_memset_aligned:
    /* Replicate byte into all 4 lanes of r1 */
    orr     r1, r1, r1, lsl #8
    orr     r1, r1, r1, lsl #16

    cmp     r2, #32
    blo     .L_memset_words

    /* 32-byte (8-word) AXI write burst loop */
    push    {r4-r10, lr}
    mov     r3, r1
    mov     r4, r1
    mov     r5, r1
    mov     r6, r1
    mov     r7, r1
    mov     r8, r1
    mov     r9, r1
    mov     r10, r1
    subs    r2, r2, #32
.L_memset_32_loop:
    stmia   r0!, {r3-r10}
    subs    r2, r2, #32
    bhs     .L_memset_32_loop
    adds    r2, r2, #32
    pop     {r4-r10, lr}

.L_memset_words:
    subs    r2, r2, #4
    blo     .L_memset_words_done
.L_memset_word_loop:
    str     r1, [r0], #4
    subs    r2, r2, #4
    bhs     .L_memset_word_loop
.L_memset_words_done:
    adds    r2, r2, #4

.L_memset_bytes:
    cbz     r2, .L_memset_ret
.L_memset_byte_loop:
    strb    r1, [r0], #1
    subs    r2, r2, #1
    bne     .L_memset_byte_loop
.L_memset_ret:
    mov     r0, ip
    bx      lr
    .size memset, . - memset
