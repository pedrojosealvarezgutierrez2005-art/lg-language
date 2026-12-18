.set MB_MAGIC,    0x1BADB002
.set MB_FLAGS,    0x00000003
.set MB_CHECKSUM, -(MB_MAGIC + MB_FLAGS)

.section .multiboot, "a"
.align 4
.long MB_MAGIC
.long MB_FLAGS
.long MB_CHECKSUM

.section .bss
.align 16
pila_nucleo_fondo:
    .skip 16384
pila_nucleo_tope:

.section .text
.global _start
.type _start, @function
_start:
    cli
    mov $pila_nucleo_tope, %esp
    xor %ebp, %ebp
    push %ebx
    push %eax
    call kmain

.bucle_alto:
    hlt
    jmp .bucle_alto
