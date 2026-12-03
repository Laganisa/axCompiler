ENTRY(_start)

PHDRS
{
    text PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}

SECTIONS
{
    . = 0x100000000;

    .text : {
        *(.text.start)
        *(.text*)
    } :text

    .rodata : {
        *(.rodata*)
        *(.eh_frame*)
    } :text

    . = ALIGN(0x10000);
    .data : {
        *(.data*)
        *(.got*)
    } :data
    .bss : {
        *(.bss*)
        *(COMMON)
    } :data
}
