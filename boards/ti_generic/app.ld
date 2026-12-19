/*
 * Linker script: TI Eval Board Template - Application Partition
 * Adjust ORIGIN/LENGTH to match your exact TI MCU datasheet!
 *   APP_FLASH   : 0x00010000 - 0x0003FF7F (192 KB - 128 B)
 *   APP_HEADER  : 0x0003FF80 - 0x0003FFFF (128 B, NOLOAD)
 *   RAM         : 0x20000000 - 0x20007EFF (32 KB - 256 B)
 *   HANDOVER    : 0x20007F00 - 0x20007FFF (256 B, NOLOAD)
 */

ENTRY(Reset_Handler)

_Min_Stack_Size = 0x800; /* 2 KB stack */

MEMORY
{
    APP_FLASH   (rx)  : ORIGIN = 0x00010000, LENGTH = 192K - 128
    APP_HEADER  (r)   : ORIGIN = 0x0003FF80, LENGTH = 128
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
    } > APP_FLASH

    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text*)
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
        _etext = .;
    } > APP_FLASH

    .app_header (NOLOAD) :
    {
        KEEP(*(.app_header))
    } > APP_HEADER

    _sidata = LOADADDR(.data);
    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > APP_FLASH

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
