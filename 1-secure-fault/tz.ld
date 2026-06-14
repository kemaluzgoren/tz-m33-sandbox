ENTRY(Reset_Handler)

MEMORY {
  CODE_S  (rx)  : ORIGIN = 0x10000000, LENGTH = 0x80000    /* Secure code (ssram-0) */
  CODE_NS (rx)  : ORIGIN = 0x28000000, LENGTH = 0x100000   /* Non-secure code + data (ssram-1) */
  RAM_S   (rwx) : ORIGIN = 0x30000000, LENGTH = 0x8000     /* Secure stack (sram0 Secure) */
}

SECTIONS {
  .vectors 0x10000000 : {
    KEEP(*(.vectors))
  } > CODE_S

  /* Place NS code (.ns_code) and NS data (.ns_rodata) into the NS memory bank.
     Only section-name wildcards are used; there are no file-name references,
     making this portable across all binutils versions. */
  .ns_code 0x28000000 : {
     KEEP(*(.ns_code*))
     KEEP(*(.ns_rodata*))
  } > CODE_NS

  .text : {
    *(.text*)
    *(.rodata*)
  } > CODE_S

  .data : {
    *(.data*)
  } > RAM_S AT> CODE_S

  .bss : {
    *(.bss*)
    *(COMMON)
  } > RAM_S

  . = ALIGN(8);
  _estack = ORIGIN(RAM_S) + LENGTH(RAM_S);
}