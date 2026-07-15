ENTRY(_reset);
MEMORY {
    flash (rx): ORIGIN = 0x08000000, LENGTH = 64k
    sram (rwx): ORIGIN = 0x20000000, LENGTH = 20k
}


_estack = ORIGIN(sram) + LENGTH(sram);
SECTIONS {
    .vectors : {
        . = ALIGN(4);
        KEEP(*(.vectors))
        . = ALIGN(4);
    } > flash

    .text : {
        . = ALIGN(4);
        *(.text)
        *(.text*)
        . = ALIGN(4);
    } > flash

    .rodata : {
        . = ALIGN(4);
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
    } > flash
    
    . = ALIGN(4);
    _sidata = .; 
    .data : {
        . = ALIGN(4);
        _sdata = .;
        *(.first_data)
        *(.data)
        *(.data*)
        _edata = .;
        . = ALIGN(4);
    } > sram AT > flash
    
    .bss : {
        . = ALIGN(4);
        _sbss = .;
        *(.bss)
        *(.bss*)
        *(COMMON)
        _ebss = .;
        . = ALIGN(4);
    } > sram
    . = ALIGN(8);
    _end = .;
}
