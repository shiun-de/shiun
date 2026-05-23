/*
 * STM32L476RGT6 linker script
 *   FLASH : 0x08000000, 1024 KiB
 *   SRAM1 : 0x20000000,   96 KiB  (main RAM)
 *   SRAM2 : 0x10000000,   32 KiB  (parity-protected, kept in STOP2)
 *
 * RM0351 §3.3.1 / §3.3.2 — memory map.
 */

ENTRY(Reset_Handler)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 1024K
    SRAM1 (rwx) : ORIGIN = 0x20000000, LENGTH = 96K
    SRAM2 (rwx) : ORIGIN = 0x10000000, LENGTH = 32K
}

_estack = ORIGIN(SRAM1) + LENGTH(SRAM1);

SECTIONS
{
    .isr_vector :
    {
        KEEP(*(.isr_vector))
    } > FLASH

    .text :
    {
        *(.text)
        *(.text*)
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
        _etext = .;
    } > FLASH

    /* .data: LMA in FLASH, VMA in SRAM1; startup copies it. */
    _sidata = LOADADDR(.data);
    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > SRAM1 AT > FLASH

    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > SRAM1

    /* Heap + stack sentinels (we don't use malloc, but mark the region). */
    ._user_heap_stack :
    {
        . = ALIGN(8);
        _end = .;
        . = . + 0x400;     /* 1 KiB minimum stack reserve */
        . = ALIGN(8);
    } > SRAM1

    /DISCARD/ :
    {
        *(.ARM.exidx*)
        *(.ARM.extab*)
    }
}
