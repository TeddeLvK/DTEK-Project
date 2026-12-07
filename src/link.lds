OUTPUT_ARCH(riscv)
ENTRY(_start)

SECTIONS
{
    . = 0x00000000;

    .text   : { *(.text.init) *(.text*) }
    .rodata : { *(.rodata*) }
    .data   : { *(.data*) *(.sdata*) }
    .bss    : { *(.sbss*) *(.bss*) *(COMMON) }

    /DISCARD/ : { *(.eh_frame*) *(.comment) *(.riscv.attributes) }
}