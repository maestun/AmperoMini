/*
 * GNU LD linker script template for MainDSP (preprocessed with -E -P -x c).
 * Mirrors MainDSP/Project/Memory/MIMXRT1052xxxxx_sdram_MP1000.scf and uses
 * MainDSP/Project/Memory/memory_layout.h as the single source of truth.
 */

#include "memory_layout.h"

ENTRY(Reset_Handler)

MEMORY
{
    /* ITCM (320 KB total) */
    VORT_ROM            (rx)  : ORIGIN = vort_start,           LENGTH = vort_size
    FIRMWARE_ROM        (rx)  : ORIGIN = Firmware_ROM_start,   LENGTH = Firmware_ROM_size
    FX1_ROM_MEM         (rwx) : ORIGIN = FX1_ROM_start,        LENGTH = FX1_ROM_size
    FX2_DRV_ROM_MEM     (rwx) : ORIGIN = FX2_DRV_ROM_start,    LENGTH = FX2_DRV_ROM_size
    AMP_ROM_MEM         (rwx) : ORIGIN = AMP_ROM_start,        LENGTH = AMP_ROM_size
    NR_ROM_MEM          (rwx) : ORIGIN = NR_ROM_start,         LENGTH = NR_ROM_size
    IR_CAB_ROM_MEM      (rwx) : ORIGIN = IR_CAB_ROM_start,     LENGTH = IR_CAB_ROM_size
    EQ_ROM_MEM          (rwx) : ORIGIN = EQ_ROM_start,         LENGTH = EQ_ROM_size
    FX3_MOD_ROM_MEM     (rwx) : ORIGIN = FX3_MOD_ROM_start,    LENGTH = FX3_MOD_ROM_size
    DLY_ROM_MEM         (rwx) : ORIGIN = DLY_ROM_start,        LENGTH = DLY_ROM_size
    REVB_ROM_MEM        (rwx) : ORIGIN = REVB_ROM_start,       LENGTH = REVB_ROM_size
    DRUM_ROM_MEM        (rwx) : ORIGIN = DRUM_ROM_start,       LENGTH = DRUM_ROM_size
    LOOP_ROM_MEM        (rwx) : ORIGIN = LOOP_ROM_start,       LENGTH = LOOP_ROM_size
    TUNER_ROM_MEM       (rwx) : ORIGIN = Tuner_ROM_start,      LENGTH = Tuner_ROM_size

    /* DTCM (160 KB total) */
    HEAP_RAM            (rw)  : ORIGIN = HEAP_RAM_start,       LENGTH = HEAP_RAM_size
    STACK_RAM           (rw)  : ORIGIN = STACK_RAM_start,      LENGTH = STACK_RAM_size
    FIRMWARE_RAM        (rw)  : ORIGIN = Firmware_RAM_start,   LENGTH = Firmware_RAM_size
    FX1_RAM_MEM         (rw)  : ORIGIN = FX1_RAM_start,        LENGTH = FX1_RAM_size
    FX2_DRV_RAM_MEM     (rw)  : ORIGIN = FX2_DRV_RAM_start,    LENGTH = FX2_DRV_RAM_size
    AMP_RAM_MEM         (rw)  : ORIGIN = AMP_RAM_start,        LENGTH = AMP_RAM_size
    NR_RAM_MEM          (rw)  : ORIGIN = NR_RAM_start,         LENGTH = NR_RAM_size
    IR_CAB_RAM_MEM      (rw)  : ORIGIN = IR_CAB_RAM_start,     LENGTH = IR_CAB_RAM_size
    EQ_RAM_MEM          (rw)  : ORIGIN = EQ_RAM_start,         LENGTH = EQ_RAM_size
    FX3_MOD_RAM_MEM     (rw)  : ORIGIN = FX3_MOD_RAM_start,    LENGTH = FX3_MOD_RAM_size
    DLY_RAM_MEM         (rw)  : ORIGIN = DLY_RAM_start,        LENGTH = DLY_RAM_size
    REVB_RAM_MEM        (rw)  : ORIGIN = REVB_RAM_start,       LENGTH = REVB_RAM_size
    DRUM_RAM_MEM        (rw)  : ORIGIN = DRUM_RAM_start,       LENGTH = DRUM_RAM_size
    LOOP_RAM_MEM        (rw)  : ORIGIN = LOOP_RAM_start,       LENGTH = LOOP_RAM_size
    TUNER_RAM_MEM       (rw)  : ORIGIN = Tuner_RAM_start,      LENGTH = Tuner_RAM_size

    /* OCRAM (32 KB, non-cacheable) */
    OCRAM               (rw)  : ORIGIN = OCRAM_start,          LENGTH = OCRAM_size

    /* SDRAM (32 MB total) */
    VOIDEO_SDRAM        (rwx) : ORIGIN = VOIDEO_MEMORY_start,  LENGTH = VOIDEO_MEMORY_size
    ALGOR_SDRAM         (rw)  : ORIGIN = ALGOR_MEMORY_start,   LENGTH = ALGOR_MEMORY_size
    FX2_DRV_SDRAM       (rw)  : ORIGIN = FX2_DRV_MEMORY_start, LENGTH = FX2_DRV_MEMORY_size
    DLAY_SDRAM          (rw)  : ORIGIN = DLAY_MEMORY_start,    LENGTH = DLAY_MEMORY_size
    REVB_SDRAM          (rw)  : ORIGIN = REVB_MEMORY_start,    LENGTH = REVB_MEMORY_size
    FX1_SDRAM           (rw)  : ORIGIN = FX1_MEMORY_start,     LENGTH = FX1_MEMORY_size
    FX3_MOD_SDRAM       (rw)  : ORIGIN = FX3_MOD_MEMORY_start, LENGTH = FX3_MOD_MEMORY_size
    LOOP_SDRAM          (rw)  : ORIGIN = LOOP_MEMORY_start,    LENGTH = LOOP_MEMORY_size
    AMP_SDRAM           (rw)  : ORIGIN = AMP_MEMORY_start,     LENGTH = AMP_MEMORY_size
}

SECTIONS
{
    /* ===================================================================== */
    /* LOAD_ROM (ITCM at 0x00000000 -> VECTOR_ROM_MP_0x00000000)             */
    /* ===================================================================== */

    .isr_vector : ALIGN(4)
    {
        KEEP(*(.isr_vector))
    } > VORT_ROM

    .text : ALIGN(4)
    {
        EXCLUDE_FILE (*Strymon*Shared*.o *Strymon*Flint*.o *Strymon*Deco*.o *Strymon*ElCapistan*.o) *(.text .text.* ". text" i.* .rev16_text .revsh_text .rrx_text)
        *(.glue_7)
        *(.glue_7t)
        *(.eh_frame)
        *(.vfp11_veneer)
        *(.v4_bx)

        KEEP(*(.init))
        KEEP(*(.fini))

        . = ALIGN(4);
        PROVIDE_HIDDEN(__preinit_array_start = .);
        KEEP(*(.preinit_array*))
        PROVIDE_HIDDEN(__preinit_array_end = .);

        . = ALIGN(4);
        PROVIDE_HIDDEN(__init_array_start = .);
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array*))
        PROVIDE_HIDDEN(__init_array_end = .);

        . = ALIGN(4);
        PROVIDE_HIDDEN(__fini_array_start = .);
        KEEP(*(SORT(.fini_array.*)))
        KEEP(*(.fini_array*))
        PROVIDE_HIDDEN(__fini_array_end = .);

        /* Startup copy table: { lma, vma, size } */
        . = ALIGN(4);
        __copy_table_start__ = .;
        LONG(LOADADDR(.data))
        LONG(ADDR(.data))
        LONG(SIZEOF(.data))
        LONG(LOADADDR(.ocram_data))
        LONG(ADDR(.ocram_data))
        LONG(SIZEOF(.ocram_data))
        __copy_table_end__ = .;

        /* Startup zero table: { vma, size } */
        . = ALIGN(4);
        __zero_table_start__ = .;
        LONG(ADDR(.bss))
        LONG(SIZEOF(.bss))
        LONG(ADDR(.ocram_bss))
        LONG(SIZEOF(.ocram_bss))
        LONG(ADDR(.fx1_rom))
        LONG(SIZEOF(.fx1_rom))
        LONG(ADDR(.fx2_drv_rom))
        LONG(SIZEOF(.fx2_drv_rom))
        LONG(ADDR(.amp_rom))
        LONG(SIZEOF(.amp_rom))
        LONG(ADDR(.nr_rom))
        LONG(SIZEOF(.nr_rom))
        LONG(ADDR(.ir_cab_rom))
        LONG(SIZEOF(.ir_cab_rom))
        LONG(ADDR(.eq_rom))
        LONG(SIZEOF(.eq_rom))
        LONG(ADDR(.fx3_mod_rom))
        LONG(SIZEOF(.fx3_mod_rom))
        LONG(ADDR(.dly_rom))
        LONG(SIZEOF(.dly_rom))
        LONG(ADDR(.revb_rom))
        LONG(SIZEOF(.revb_rom))
        LONG(ADDR(.fx1_ram))
        LONG(SIZEOF(.fx1_ram))
        LONG(ADDR(.fx2_drv_ram))
        LONG(SIZEOF(.fx2_drv_ram))
        LONG(ADDR(.amp_ram))
        LONG(SIZEOF(.amp_ram))
        LONG(ADDR(.nr_ram))
        LONG(SIZEOF(.nr_ram))
        LONG(ADDR(.ir_cab_ram))
        LONG(SIZEOF(.ir_cab_ram))
        LONG(ADDR(.eq_ram))
        LONG(SIZEOF(.eq_ram))
        LONG(ADDR(.fx3_mod_ram))
        LONG(SIZEOF(.fx3_mod_ram))
        LONG(ADDR(.dly_ram))
        LONG(SIZEOF(.dly_ram))
        LONG(ADDR(.revb_ram))
        LONG(SIZEOF(.revb_ram))
        LONG(ADDR(.fx2_drv_sdram))
        LONG(SIZEOF(.fx2_drv_sdram))
        LONG(ADDR(.dlay_sdram))
        LONG(SIZEOF(.dlay_sdram))
        LONG(ADDR(.revb_sdram))
        LONG(SIZEOF(.revb_sdram))
        LONG(ADDR(.fx1_sdram))
        LONG(SIZEOF(.fx1_sdram))
        LONG(ADDR(.loop_sdram))
        LONG(SIZEOF(.loop_sdram))
        LONG(ADDR(.amp_sdram))
        LONG(SIZEOF(.amp_sdram))
        __zero_table_end__ = .;

        . = ALIGN(4);
    } > FIRMWARE_ROM

    .ARM.exidx : ALIGN(4)
    {
        __exidx_start = .;
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
        __exidx_end = .;
    } > FIRMWARE_ROM

    /* Fixed ITCM algorithm code slots (NOLOAD, zeroed at startup) */
    .fx1_rom     (NOLOAD) : { KEEP(*(FX1_ROM)) }     > FX1_ROM_MEM
    .fx2_drv_rom (NOLOAD) : { KEEP(*(FX2_DRV_ROM)) } > FX2_DRV_ROM_MEM
    .amp_rom     (NOLOAD) : { KEEP(*(AMP_ROM)) }     > AMP_ROM_MEM
    .nr_rom      (NOLOAD) : { KEEP(*(NR_ROM)) }      > NR_ROM_MEM
    .ir_cab_rom  (NOLOAD) : { KEEP(*(IR_CAB_ROM)) }  > IR_CAB_ROM_MEM
    .eq_rom      (NOLOAD) : { KEEP(*(EQ_ROM)) }      > EQ_ROM_MEM
    .fx3_mod_rom (NOLOAD) : { KEEP(*(FX3_MOD_ROM)) } > FX3_MOD_ROM_MEM
    .dly_rom     (NOLOAD) : { KEEP(*(DLY_ROM)) }     > DLY_ROM_MEM
    .revb_rom    (NOLOAD) : { KEEP(*(REVB_ROM)) }    > REVB_ROM_MEM
    .drum_rom    (NOLOAD) : { KEEP(*(DRUM_ROM)) }    > DRUM_ROM_MEM
    .loop_rom    (NOLOAD) : { KEEP(*(LOOP_ROM)) }    > LOOP_ROM_MEM
    .tuner_rom   (NOLOAD) : { KEEP(*(Tuner_ROM)) }   > TUNER_ROM_MEM

    /* ===================================================================== */
    /* DTCM (Heap, Stack, Firmware RAM, Fixed Algorithm RAM slots)           */
    /* ===================================================================== */

    .heap (NOLOAD) : ALIGN(8)
    {
        __HeapBase = .;
        . = ORIGIN(HEAP_RAM) + LENGTH(HEAP_RAM);
        __HeapLimit = .;
    } > HEAP_RAM

    .stack (NOLOAD) : ALIGN(8)
    {
        __StackLimit = .;
        . = ORIGIN(STACK_RAM) + LENGTH(STACK_RAM);
        __StackTop = .;
    } > STACK_RAM

    /* ===================================================================== */
    /* LOAD_ROM2 (SDRAM at 0x80000000 -> VOIDEO_MEMORY_SDRAM_Name_0x800000000) */
    /* ===================================================================== */

    .sdram_rodata : ALIGN(4)
    {
        *(.rodata .rodata.* .constdata .constdata.* .conststring .conststring.*)
        /* Cached executable SDRAM, included in the existing second load image. */
        . = ALIGN(32);
        *(.sky_kernels)
        *Strymon*Shared*.o(.text .text.*)
        *Strymon*Flint*.o(.text .text.*)
        *Strymon*Deco*.o(.text .text.*)
        *Strymon*ElCapistan*.o(.text .text.*)
        . = ALIGN(4);
    } > VOIDEO_SDRAM

    /* OCRAM (Non-cacheable DMA buffers + overflow RAM matching scatter .ANY) */
    .ocram_data : ALIGN(4)
    {
        *(NonCacheable.init)
        *sai1_edma.o(.data .data.*)
        *sai2_edma.o(.data .data.*)
        . = ALIGN(4);
    } > OCRAM AT> VOIDEO_SDRAM

    .ocram_bss (NOLOAD) : ALIGN(4)
    {
        *(NonCacheable)
        *(NoCacheRam.LSPI)
        *(NoCacheRam.*)
        *sai1_edma.o(.bss .bss.* COMMON)
        *sai2_edma.o(.bss .bss.* COMMON)
        . = ALIGN(4);
    } > OCRAM

    /* DTCM Firmware RAM (LMA placed in ITCM LOAD_ROM right after .text) */
    .data : ALIGN(4)
    {
        *(.data .data.*)
        . = ALIGN(4);
    } > FIRMWARE_RAM AT> FIRMWARE_ROM

    /* After the .data load image. Initialized by the first Poly Whammy
     * instance, before audio starts. No additional bytes in the USB image. */
    .pw_tables (NOLOAD) : ALIGN(32)
    {
        *(.pw_tables)
    } > FIRMWARE_ROM

    .bss (NOLOAD) : ALIGN(4)
    {
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(4);
    } > FIRMWARE_RAM

    /* Fixed DTCM algorithm RAM slots (NOLOAD) */
    .fx1_ram     (NOLOAD) : { KEEP(*(FX1_RAM)) }     > FX1_RAM_MEM
    .fx2_drv_ram (NOLOAD) : { KEEP(*(FX2_DRV_RAM)) } > FX2_DRV_RAM_MEM
    .amp_ram     (NOLOAD) : { KEEP(*(AMP_RAM)) }     > AMP_RAM_MEM
    .nr_ram      (NOLOAD) : { KEEP(*(NR_RAM)) }      > NR_RAM_MEM
    .ir_cab_ram  (NOLOAD) : { KEEP(*(IR_CAB_RAM)) }  > IR_CAB_RAM_MEM
    .eq_ram      (NOLOAD) : { KEEP(*(EQ_RAM)) }      > EQ_RAM_MEM
    .fx3_mod_ram (NOLOAD) : { KEEP(*(FX3_MOD_RAM)) } > FX3_MOD_RAM_MEM
    .dly_ram     (NOLOAD) : { KEEP(*(DLY_RAM)) }     > DLY_RAM_MEM
    .revb_ram    (NOLOAD) : { KEEP(*(REVB_RAM)) }    > REVB_RAM_MEM
    .drum_ram    (NOLOAD) : { KEEP(*(DRUM_RAM)) }    > DRUM_RAM_MEM
    .loop_ram    (NOLOAD) : { KEEP(*(LOOP_RAM)) }    > LOOP_RAM_MEM
    .tuner_ram   (NOLOAD) : { KEEP(*(Tuner_RAM)) }   > TUNER_RAM_MEM

    /* Fixed SDRAM algorithm working buffers (NOLOAD) */
    .algor_sdram   (NOLOAD) : { KEEP(*(ALGOR_MEMORY_SDRAM)) }   > ALGOR_SDRAM
    .fx2_drv_sdram (NOLOAD) : { KEEP(*(FX2_DRV_MEMORY_SDRAM)) } > FX2_DRV_SDRAM
    .dlay_sdram    (NOLOAD) : { KEEP(*(DLAY_MEMORY_SDRAM)) }    > DLAY_SDRAM
    .revb_sdram    (NOLOAD) : { KEEP(*(REVB_MEMORY_SDRAM)) }    > REVB_SDRAM
    .fx1_sdram     (NOLOAD) : { KEEP(*(FX1_MEMORY_SDRAM)) }     > FX1_SDRAM
    .fx3_mod_sdram (NOLOAD) : { KEEP(*(FX3_MOD_MEMORY_SDRAM)) } > FX3_MOD_SDRAM
    .loop_sdram    (NOLOAD) : { KEEP(*(LOOP_MEMORY_SDRAM)) }    > LOOP_SDRAM
    /* Dedicated fallback SDRAM pool for multi-instance native DSP effects (NOLOAD, zero binary size impact) */
    .native_sdram (NOLOAD) : ALIGN(8)
    {
        KEEP(*(NATIVE_FX_SDRAM))
        . = ALIGN(8);
    } > LOOP_SDRAM

    .amp_sdram     (NOLOAD) : { KEEP(*(AMP_MEMORY_SDRAM)) }     > AMP_SDRAM

    /DISCARD/ :
    {
        *(.ARM.attributes)
        *(.comment)
    }
}
