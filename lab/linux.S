.text
.global _start
_start:
    call main
    mov %eax, %edi
    test %eax, %eax
    jne exit_test
    lea success(%rip), %rsi
    mov $length, %edx
    mov $1, %eax
    mov $1, %edi
    syscall
    xor %edi, %edi
exit_test:
    mov $60, %eax
    syscall
#if defined(VM_TEST) || defined(STACK_TEST) || defined(SEMA_TEST)
/* No assembly fixtures for virtual memory. */
#elif defined(CALLS)
#include "batch.s"
#include "calls.s"
#elif defined(CHAINS)
#include "batch.s"
#include "chains.s"
#elif defined(BATCH)
#include "batch.s"
#else
.set original, _original
.global original
#ifdef LEAF
#include "leaf.s"
#else
#include "demo.s"
#endif
#endif
.section .rodata
success:
#ifdef SEMA_TEST
    .ascii "OK: semaforos virtuais\n"
#elif defined(STACK_TEST)
    .ascii "OK: pilha validada\n"
#elif defined(VM_TEST)
    .ascii "OK: memoria validada\n"
#elif defined(CALLS)
    .ascii "OK: chamadas validadas\n"
#elif defined(CHAINS)
    .ascii "OK: pares validados\n"
#elif defined(BATCH)
    .ascii "OK: lote validado\n"
#elif defined(LEAF)
    .ascii "OK: 100064 casos\n"
#else
    .ascii "OK: 1026 casos\n"
#endif
.set length, .-success
.section .note.GNU-stack,"",@progbits
