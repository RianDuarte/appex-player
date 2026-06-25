/* 5.0A Kernel Linker Script
 * Flat binary loaded at GPA 0x0000 by hypervisor.
 * .text at 0x0000, timer_handler at 0x0400.
 */
SECTIONS
{
    . = 0x0000;
    .text : {
        *(.text*)
        *(.rdata*)
    }
    . = 0x0400;
    .handler : {
        *(timer_handler_section)
    }
}
