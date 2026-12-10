OUTPUT_ARCH("riscv")

ENTRY(_reset_entry)

__heap_size = 8K;
__stack_size = 8K;
__stack_remain_size = 1K;

MEMORY
{
	dlm (xrw)     : ORIGIN = 0x80000, LENGTH = 32K
	ilm (rx)      : ORIGIN = 0, LENGTH = 32K
	flash(rx)     : ORIGIN = 0x10000000 , LENGTH = 1024K
	idlog (rw)    : ORIGIN = 0x60000000, LENGTH = 256M   /* Fake region for ID_Log */
}

SECTIONS
{
  	.init :
	{
		__ilm_start = .;
	    KEEP (*(SORT_NONE(.init)))
		. = ALIGN(4);
	} >ilm AT>flash
		.ram_code :
	{
		KEEP(*(.ram_code ))
		. = ALIGN(4);
	} >ilm AT>flash
	.ilm_code :
	{
        __float_sec_start = .;
		*(.float_sec)
		__float_sec_end = .;
		*(.ilm_code)
		*trap.o(.text .text.*)
		*flash_start.o(.text .text.*)
		*save-restore.o(.text .text.*)
		*sleep.o(.text .text.* .rodata .rodata.*)
		*drv_gpio.o(.text .text.* .rodata .rodata.*)
		*drv_cpr.o(.text .text.* .rodata .rodata.*)
		*drv_pmu.o(.text .text.* .rodata .rodata.*)
		*drv_rtc.o(.text .text.* .rodata .rodata.*)
		*drv_systimer.o(.text .text.* .rodata .rodata.*)
		*drv_nor_flash.o(.text .text.* .rodata .rodata.*)
		*drv_dwc_ssi.o(.text .text.* .rodata .rodata.*)
		*drv_dmac.o(.text .text.* .rodata .rodata.*)
		*task_idle.o(.text .text.* .rodata .rodata.*)
		*memcmp.S.o(.text .text.* .rodata .rodata.*)
		*memcpy.S.o(.text .text.* .rodata .rodata.*)
		*memset.S.o(.text .text.* .rodata .rodata.*)
		*md_memcpy.o(.text .text.* .rodata .rodata.*)
		*_lshrdi3.o(.text .text.* .rodata .rodata.*)
		*_ashldi3.o(.text .text.* .rodata .rodata.*)
		*strncmp.S.o(.text .text.* .rodata .rodata.*)
		*(.text .text.*)
		*(.rodata .rodata.*)
		__ilm_end = .;
		. = ALIGN(4);
	} >ilm AT>flash

  	.text :
  	{

		. = ALIGN(4);
  	} >flash AT>flash

	.rodata	:
	{

		. = ALIGN(4);
	} >flash AT>flash

	.eh_frame_hdr :
	{
		*(.eh_frame_hdr )
	} >flash AT>flash

	. = ALIGN(0x20);
	.eh_frame 	:
	{
		KEEP(*(.eh_frame ))
	} >flash AT>flash
	. = ALIGN(4);

    .rwdata	:
	{
		_vmadata = .;
		*(.data .data.* .gnu.linkonce.d.* ) KEEP(*(.gnu.linkonce.d.*personality* )) SORT(CONSTRUCTORS)
		*(.srodata.cst16 ) *(.srodata.cst8 ) *(.srodata.cst4 ) *(.srodata.cst2 ) *(.srodata .srodata.* ) *(.sdata .sdata.* .gnu.linkonce.s.* ) *(.sdata2 .sdata2.* .gnu.linkonce.s.* )
		_edata = .;
		. = ALIGN(4);
	}>dlm AT>flash

  /* used by the startup to initialize data */
	PROVIDE(_lmadata = LOADADDR(.rwdata));

  	.bss	:
  	{
  		__bss_start = .;
  		*(.sbss*)
	    *(.bss .bss.*)
		*(COMMON)
		__bss_end = .;
  	} >dlm AT>dlm

  	.heap ORIGIN(dlm) + LENGTH(dlm) - __stack_size - __heap_size:
  	{
		/* end is the starting address of the heap, the heap grows upward */
		PROVIDE ( __heap_start = . );
		PROVIDE ( __heap_end = ORIGIN(dlm) + LENGTH(dlm) - __stack_size);
	}

  	.stack ORIGIN(dlm) + LENGTH(dlm) - __stack_size:
  	{
		PROVIDE ( __stack_limit = .);
		PROVIDE ( __stack_trap = __stack_limit +__stack_remain_size);
		PROVIDE ( __stack_top = ORIGIN(dlm) + LENGTH(dlm));
	}

	.to_be_stripped_from_bin :
	{
		__idlog_start = .;
		KEEP(*(.to_be_stripped_from_bin))
		__idlog_end = .;
	} >idlog

}
