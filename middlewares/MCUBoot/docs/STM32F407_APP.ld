/**
 * STM32F407_APP.ld
 * Linker script for the APPLICATION image that runs under MCUBoot
 * (SWAP_USING_SCRATCH or any other MCUBoot strategy).
 *
 * ── Key differences from a bare-metal application linker script ──────────
 *
 *  1. FLASH origin is offset by MCUBOOT_HEADER_SIZE (32 bytes).
 *     The MCUBoot image header occupies the first 32 bytes of the primary
 *     slot.  The ARM vector table begins immediately after the header.
 *     If the origin is not offset, the vector table would overwrite the
 *     header and MCUBoot would not find a valid image magic.
 *
 *  2. FLASH length is reduced by MCUBOOT_HEADER_SIZE + TRAILER_SIZE.
 *     The linker must not let code/data spill into the trailer area at
 *     the end of the slot, which MCUBoot uses to store swap state.
 *
 *     Trailer size for BOOT_MAX_ALIGN=4, 2 sectors per slot = 40 bytes.
 *     (See flash_layout.h for the derivation.)
 *
 *  3. SCB->VTOR must be set in SystemInit() before any interrupt fires.
 *     The Cortex-M reset handler defaults VTOR to 0x08000000 (the
 *     bootloader's vector table).  If the application does not relocate
 *     it, the first interrupt will jump into the bootloader instead of
 *     the application.
 *
 * ── How to derive ORIGIN and LENGTH for a different flash layout ─────────
 *
 *   FLASH ORIGIN = primary_slot_base + MCUBOOT_HEADER_SIZE
 *                = 0x08020000 + 32 = 0x08020020
 *
 *   FLASH LENGTH = slot_size - MCUBOOT_HEADER_SIZE - trailer_size
 *                = 262144 - 32 - 40 = 262072 bytes
 *                (expressed in the linker as the slot_size minus padding)
 *
 * ── Constants (must match flash_layout.h) ────────────────────────────────
 *
 *   Primary slot base:    0x08020000
 *   Primary slot size:    0x00040000  (256 KB)
 *   MCUBoot header size:  0x00000020  (32 bytes)
 *   Trailer size:         0x00000028  (40 bytes)
 */

/* ── Memory regions ─────────────────────────────────────────────────────── */
MEMORY
{
  /*
   * FLASH starts at primary_slot_base + header_size.
   * LENGTH = slot_size - header_size - trailer_size
   *        = 0x40000 - 0x20 - 0x28 = 0x3FFB8
   */
  FLASH (rx)  : ORIGIN = 0x08020020, LENGTH = 0x3FFB8

  /* Full SRAM1 – MCUBoot does not permanently use any SRAM, so the
   * application has the entire 128 KB.                                    */
  RAM   (xrw) : ORIGIN = 0x20000000, LENGTH = 128K
}

/* ── Stack / heap ──────────────────────────────────────────────────────── */
_Min_Heap_Size  = 0x2000;   /* 8 KB – tune to your application's needs      */
_Min_Stack_Size = 0x1000;   /* 4 KB                                          */

/* ── Entry point ─────────────────────────────────────────────────────────── */
ENTRY(Reset_Handler)

/* ── Exported symbols used by the application's startup code ─────────────── */

/*
 * Primary slot base address.  The application's SystemInit() uses this
 * to relocate SCB->VTOR:
 *
 *   extern uint32_t __mcuboot_slot_base;
 *   SCB->VTOR = (uint32_t)&__mcuboot_slot_base + MCUBOOT_HEADER_SIZE;
 *
 * Or simply hardcode: SCB->VTOR = 0x08020020;
 */
__mcuboot_slot_base   = 0x08020000;
__mcuboot_hdr_size    = 0x00000020;   /* 32 bytes */
__mcuboot_trailer_sz  = 0x00000028;   /* 40 bytes */

/* ── Sections ────────────────────────────────────────────────────────────── */
SECTIONS
{
  /* ── ARM vector table ────────────────────────────────────────────────── *
   *                                                                         *
   * The vector table is the first thing in the application's FLASH region, *
   * immediately after the MCUBoot image header.  SCB->VTOR is set to       *
   * ORIGIN(FLASH) = 0x08020020 in SystemInit().                            *
   *                                                                         *
   * The bootloader jumps here using:                                        *
   *   app_vtor = slot_base + rsp.br_image_off + rsp.br_hdr_size            *
   *            = 0x08020000 + 0 + 32 = 0x08020020                          */
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } >FLASH

  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text*)
    *(.rodata)
    *(.rodata*)
    KEEP(*(.eh_frame))
    . = ALIGN(4);
    _etext = .;
  } >FLASH

  .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH
  .ARM :
  {
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
  } >FLASH

  .preinit_array :
  {
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP(*(.preinit_array*))
    PROVIDE_HIDDEN (__preinit_array_end   = .);
  } >FLASH

  .init_array :
  {
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP(*(SORT(.init_array.*)))
    KEEP(*(.init_array*))
    PROVIDE_HIDDEN (__init_array_end   = .);
  } >FLASH

  .fini_array :
  {
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP(*(SORT(.fini_array.*)))
    KEEP(*(.fini_array*))
    PROVIDE_HIDDEN (__fini_array_end   = .);
  } >FLASH

  _sidata = LOADADDR(.data);

  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    *(.RamFunc)
    *(.RamFunc*)
    . = ALIGN(4);
    _edata = .;
  } >RAM AT>FLASH

  .bss :
  {
    . = ALIGN(4);
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >RAM

  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE (end = .);
    PROVIDE (_end = .);
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM

  _estack = ORIGIN(RAM) + LENGTH(RAM);

  .ARM.attributes 0 : { *(.ARM.attributes) }

  /DISCARD/ : { libc.a(*) libm.a(*) libgcc.a(*) }
}

/* ── Sanity checks ───────────────────────────────────────────────────────── */
ASSERT(SIZEOF(.text) + SIZEOF(.data) <= LENGTH(FLASH),
       "Application too large for primary slot!")

ASSERT(SIZEOF(.data) + SIZEOF(.bss) + _Min_Heap_Size + _Min_Stack_Size
       <= LENGTH(RAM),
       "Application RAM usage exceeds SRAM!")
