/*
 * Linker script: TI Eval Board Template - Bootloader Partition
 * Adjust ORIGIN/LENGTH to match your exact TI MCU datasheet!
 *   BOOT_FLASH  : 0x00000000 - 0x0000FF7F (64 KB - 128 B)
 *   BOOT_HEADER : 0x0000FF80 - 0x0000FFFF (128 B, NOLOAD)
 *   RAM         : 0x20000000 - 0x20007EFF (32 KB - 256 B)
 *   HANDOVER    : 0x20007F00 - 0x20007FFF (256 B, NOLOAD)
 */

ENTRY(Reset_Handler)

_Min_Stack_Size = 0x800; /* 2 KB stack */

MEMORY
{
    BOOT_FLASH  (rx)  : ORIGIN = 0x00000000, LENGTH = 64K - 128
    BOOT_HEADER (r)   : ORIGIN = 0x0000FF80, LENGTH = 128
    RAM         (xrw) : ORIGIN = 0x20000000, LENGTH = 32K - 0x100
    HANDOVER    (rw)  : ORIGIN = 0x20007F00, LENGTH = 0x100
}

_estack         = ORIGIN(RAM) + LENGTH(RAM);
_handover_start = ORIGIN(HANDOVER);
_handover_end   = ORIGIN(HANDOVER) + LENGTH(HANDOVER);

SECTIONS
{
    .isr_vector :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } > BOOT_FLASH

    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text*)
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
        _etext = .;
    } > BOOT_FLASH

    .boot_header (NOLOAD) :
    {
        KEEP(*(.boot_header))
    } > BOOT_HEADER

    _sidata = LOADADDR(.data);
    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > BOOT_FLASH

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    ._user_stack (NOLOAD) :
    {
        . = ALIGN(8);
        . = . + _Min_Stack_Size;
        . = ALIGN(8);
    } > RAM

    .handover (NOLOAD) :
    {
        . = ALIGN(4);
        KEEP(*(.handover))
        . = ALIGN(4);
    } > HANDOVER

    /DISCARD/ :
    {
        *(.ARM.exidx*)
        *(.ARM.extab*)
    }
}
