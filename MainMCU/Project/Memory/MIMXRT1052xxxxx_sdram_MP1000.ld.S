/*
 * GNU LD linker script template for MainMCU (preprocessed with -E -P -x c).
 * Mirrors MainMCU/Project/Memory/MIMXRT1052xxxxx_sdram_MP1000.scf and uses
 * MainMCU/Project/Memory/memory_layout.h as the single source of truth.
 */

#include "memory_layout.h"

ENTRY(Reset_Handler)

MEMORY
{
    /* ITCM (320 KB total) */
    VORT_ROM            (rx)  : ORIGIN = vort_start,             LENGTH = vort_size
    FIRMWARE_ROM        (rx)  : ORIGIN = Firmware_ROM_start,     LENGTH = Firmware_ROM_size
    FX1_ROM_MEM         (rwx) : ORIGIN = FX1_ROM_start,          LENGTH = FX1_ROM_size
    FX2_DRV_ROM_MEM     (rwx) : ORIGIN = FX2_DRV_ROM_start,      LENGTH = FX2_DRV_ROM_size
    AMP_ROM_MEM         (rwx) : ORIGIN = AMP_ROM_start,          LENGTH = AMP_ROM_size
    NR_ROM_MEM          (rwx) : ORIGIN = NR_ROM_start,           LENGTH = NR_ROM_size
    IR_CAB_ROM_MEM      (rwx) : ORIGIN = IR_CAB_ROM_start,       LENGTH = IR_CAB_ROM_size
    EQ_ROM_MEM          (rwx) : ORIGIN = EQ_ROM_start,           LENGTH = EQ_ROM_size
    FX3_MOD_ROM_MEM     (rwx) : ORIGIN = FX3_MOD_ROM_start,      LENGTH = FX3_MOD_ROM_size
    DLY_ROM_MEM         (rwx) : ORIGIN = DLY_ROM_start,          LENGTH = DLY_ROM_size
    REVB_ROM_MEM        (rwx) : ORIGIN = REVB_ROM_start,         LENGTH = REVB_ROM_size
    DRUM_ROM_MEM        (rwx) : ORIGIN = DRUM_ROM_start,         LENGTH = DRUM_ROM_size
    LOOP_ROM_MEM        (rwx) : ORIGIN = LOOP_ROM_start,         LENGTH = LOOP_ROM_size
    TUNER_ROM_MEM       (rwx) : ORIGIN = Tuner_ROM_start,        LENGTH = Tuner_ROM_size

    /* DTCM (128 KB total) */
    HEAP_RAM            (rw)  : ORIGIN = HEAP_RAM_start,         LENGTH = HEAP_RAM_size
    STACK_RAM           (rw)  : ORIGIN = STACK_RAM_start,        LENGTH = STACK_RAM_size
    FIRMWARE_RAM        (rw)  : ORIGIN = Firmware_RAM_start,     LENGTH = Firmware_RAM_size
    FX1_RAM_MEM         (rw)  : ORIGIN = FX1_RAM_start,          LENGTH = FX1_RAM_size
    FX2_DRV_RAM_MEM     (rw)  : ORIGIN = FX2_DRV_RAM_start,      LENGTH = FX2_DRV_RAM_size
    AMP_RAM_MEM         (rw)  : ORIGIN = AMP_RAM_start,          LENGTH = AMP_RAM_size
    NR_RAM_MEM          (rw)  : ORIGIN = NR_RAM_start,           LENGTH = NR_RAM_size
    IR_CAB_RAM_MEM      (rw)  : ORIGIN = IR_CAB_RAM_start,       LENGTH = IR_CAB_RAM_size
    EQ_RAM_MEM          (rw)  : ORIGIN = EQ_RAM_start,           LENGTH = EQ_RAM_size
    FX3_MOD_RAM_MEM     (rw)  : ORIGIN = FX3_MOD_RAM_start,      LENGTH = FX3_MOD_RAM_size
    DLY_RAM_MEM         (rw)  : ORIGIN = DLY_RAM_start,          LENGTH = DLY_RAM_size
    REVB_RAM_MEM        (rw)  : ORIGIN = REVB_RAM_start,         LENGTH = REVB_RAM_size
    DRUM_RAM_MEM        (rw)  : ORIGIN = DRUM_RAM_start,         LENGTH = DRUM_RAM_size
    LOOP_RAM_MEM        (rw)  : ORIGIN = LOOP_RAM_start,         LENGTH = LOOP_RAM_size
    TUNER_RAM_MEM       (rw)  : ORIGIN = Tuner_RAM_start,        LENGTH = Tuner_RAM_size

    /* OCRAM (64 KB, non-cacheable) */
    OCRAM               (rw)  : ORIGIN = OCRAM_Start_Adders,     LENGTH = OCRAM_TOTAL_SIZE

    /* SDRAM (32 MB total) */
    VOIDEO_SDRAM        (rwx) : ORIGIN = VOIDEO_MEMORY_start,    LENGTH = VOIDEO_MEMORY_size
    ALGOR_SDRAM         (rw)  : ORIGIN = ALGOR_MEMORY_start,     LENGTH = ALGOR_MEMORY_size
    TUNER_TAB_SDRAM     (rwx) : ORIGIN = TUNER_TAB_MEMORY_start, LENGTH = TUNER_TAB_MEMORY_size
    DLAY_SDRAM          (rw)  : ORIGIN = DLAY_MEMORY_start,      LENGTH = DLAY_MEMORY_size
    REVB_SDRAM          (rw)  : ORIGIN = REVB_MEMORY_start,      LENGTH = REVB_MEMORY_size
    DRUM_SDRAM          (rw)  : ORIGIN = DRUM_MEMORY_start,      LENGTH = DRUM_MEMORY_size
    LOOP_SDRAM          (rw)  : ORIGIN = LOOP_MEMORY_start,      LENGTH = LOOP_MEMORY_size
    LCD_VRAM_SDRAM      (rw)  : ORIGIN = LCD_VRAM_IN_SDRAM_Addr, LENGTH = LCD_VRAM_IN_SDRAM_Size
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
        *(EXCLUDE_FILE(*tunerlib.o) .text EXCLUDE_FILE(*tunerlib.o) .text.* ". text" EXCLUDE_FILE(*tunerlib.o) i.* .rev16_text .revsh_text .rrx_text)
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
        LONG(LOADADDR(.tuner_ro))
        LONG(ADDR(.tuner_ro))
        LONG(SIZEOF(.tuner_ro))
        LONG(LOADADDR(.ocram_data))
        LONG(ADDR(.ocram_data))
        LONG(SIZEOF(.ocram_data))
        __copy_table_end__ = .;

        /* Startup zero table: { vma, size } */
        . = ALIGN(4);
        __zero_table_start__ = .;
        LONG(ADDR(.bss))
        LONG(SIZEOF(.bss))
        LONG(ADDR(.sdram_noncacheable))
        LONG(SIZEOF(.sdram_noncacheable))
        LONG(ADDR(.ocram_bss))
        LONG(SIZEOF(.ocram_bss))
        LONG(ADDR(.lcd_vram))
        LONG(SIZEOF(.lcd_vram))
        __zero_table_end__ = .;

        . = ALIGN(4);
    } > FIRMWARE_ROM

    .ARM.exidx : ALIGN(4)
    {
        __exidx_start = .;
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
        __exidx_end = .;
    } > FIRMWARE_ROM

    /* Fixed ITCM algorithm slots (NOLOAD) */
    .fx1_rom     (NOLOAD) : { *(FX1_ROM) }     > FX1_ROM_MEM
    .fx2_drv_rom (NOLOAD) : { *(FX2_DRV_ROM) } > FX2_DRV_ROM_MEM
    .amp_rom     (NOLOAD) : { *(AMP_ROM) }     > AMP_ROM_MEM
    .nr_rom      (NOLOAD) : { *(NR_ROM) }      > NR_ROM_MEM
    .ir_cab_rom  (NOLOAD) : { *(IR_CAB_ROM) }  > IR_CAB_ROM_MEM
    .eq_rom      (NOLOAD) : { *(EQ_ROM) }      > EQ_ROM_MEM
    .fx3_mod_rom (NOLOAD) : { *(FX3_MOD_ROM) } > FX3_MOD_ROM_MEM
    .dly_rom     (NOLOAD) : { *(DLY_ROM) }     > DLY_ROM_MEM
    .revb_rom    (NOLOAD) : { *(REVB_ROM) }    > REVB_ROM_MEM
    .drum_rom    (NOLOAD) : { *(DRUM_ROM) }    > DRUM_ROM_MEM
    .loop_rom    (NOLOAD) : { *(LOOP_ROM) }    > LOOP_ROM_MEM
    .tuner_rom   (NOLOAD) : { *(Tuner_ROM) }   > TUNER_ROM_MEM

    /* ===================================================================== */
    /* DTCM (Heap, Stack, Firmware RAM)                                      */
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
        *(NonCacheable.init)
        *(EXCLUDE_FILE(*tunerlib.o) .rodata EXCLUDE_FILE(*tunerlib.o) .rodata.* EXCLUDE_FILE(*tunerlib.o) .constdata EXCLUDE_FILE(*tunerlib.o) .constdata.* EXCLUDE_FILE(*tunerlib.o) .conststring EXCLUDE_FILE(*tunerlib.o) .conststring.*)
        . = ALIGN(4);
    } > VOIDEO_SDRAM

    /* tunerlib.o code & constdata: VMA in TUNER_TAB_SDRAM, LMA packed in LOAD_ROM2 */
    .tuner_ro : ALIGN(4)
    {
        *(TUNER_TAB_MEMORY_SDRAM)
        *tunerlib.o(i.* .text .text.* .rodata .rodata.* .constdata .constdata.* .conststring .conststring.*)
        . = ALIGN(4);
    } > TUNER_TAB_SDRAM AT> VOIDEO_SDRAM

    /* OCRAM (USB stack + non-cacheable DMA buffers): LMA packed in LOAD_ROM2 */
    .ocram_data : ALIGN(4)
    {
        *usb_phy.o(.data .data.*)
        *usb_osa_bm.o(.data .data.*)
        *usb_device_dci.o(.data .data.*)
        *usb_device_ehci.o(.data .data.*)
        *audio_speaker.o(.data .data.*)
        *usb_device_audio.o(.data .data.*)
        *usb_device_ch9.o(.data .data.*)
        *usb_device_descriptor.o(.data .data.*)
        *USBD_MIDI.o(.data .data.*)
        *(NonCacheable2.init)
        *(m_usb_dma_init_data)
        . = ALIGN(4);
    } > OCRAM AT> VOIDEO_SDRAM

    /* NonCacheable (8 MB emWin GUI heap) in SDRAM after all LOAD_ROM2 LMAs */
    .sdram_noncacheable (NOLOAD) : ALIGN(32)
    {
        *(NonCacheable)
        . = ALIGN(4);
    } > VOIDEO_SDRAM

    .ocram_bss (NOLOAD) : ALIGN(4)
    {
        *(USB_RAM)
        *(m_usb_global .bss.m_usb_global)
        *(m_usb_bdt .bss.m_usb_bdt)
        *(m_usb_dma_noninit_data)
        *usb_phy.o(.bss .bss.* COMMON)
        *usb_osa_bm.o(.bss .bss.* COMMON)
        *usb_device_dci.o(.bss .bss.* COMMON)
        *usb_device_ehci.o(.bss .bss.* COMMON)
        *audio_speaker.o(.bss .bss.* COMMON)
        *usb_device_audio.o(.bss .bss.* COMMON)
        *usb_device_ch9.o(.bss .bss.* COMMON)
        *usb_device_descriptor.o(.bss .bss.* COMMON)
        *USBD_MIDI.o(.bss .bss.* COMMON)
        *(NonCacheable2)
        *(NoCacheRam.*)
        *(NoCacheRam.LSPI)
        . = ALIGN(4);
    } > OCRAM

    /* DTCM Firmware RAM (LMA placed in ITCM LOAD_ROM right after .text) */
    .data : ALIGN(4)
    {
        *(.data .data.*)
        . = ALIGN(4);
    } > FIRMWARE_RAM AT> FIRMWARE_ROM

    .bss (NOLOAD) : ALIGN(4)
    {
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(4);
    } > FIRMWARE_RAM

    /* Fixed DTCM algorithm RAM slots (NOLOAD) */
    .fx1_ram     (NOLOAD) : { *(FX1_RAM) }     > FX1_RAM_MEM
    .fx2_drv_ram (NOLOAD) : { *(FX2_DRV_RAM) } > FX2_DRV_RAM_MEM
    .amp_ram     (NOLOAD) : { *(AMP_RAM) }     > AMP_RAM_MEM
    .nr_ram      (NOLOAD) : { *(NR_RAM) }      > NR_RAM_MEM
    .ir_cab_ram  (NOLOAD) : { *(IR_CAB_RAM) }  > IR_CAB_RAM_MEM
    .eq_ram      (NOLOAD) : { *(EQ_RAM) }      > EQ_RAM_MEM
    .fx3_mod_ram (NOLOAD) : { *(FX3_MOD_RAM) } > FX3_MOD_RAM_MEM
    .dly_ram     (NOLOAD) : { *(DLY_RAM) }     > DLY_RAM_MEM
    .revb_ram    (NOLOAD) : { *(REVB_RAM) }    > REVB_RAM_MEM
    .drum_ram    (NOLOAD) : { *(DRUM_RAM) }    > DRUM_RAM_MEM
    .loop_ram    (NOLOAD) : { *(LOOP_RAM) }    > LOOP_RAM_MEM
    .tuner_ram   (NOLOAD) : { *(Tuner_RAM) }   > TUNER_RAM_MEM

    /* Fixed SDRAM regions (NOLOAD) */
    .algor_sdram (NOLOAD) : { *(ALGOR_MEMORY_SDRAM) } > ALGOR_SDRAM
    .dlay_sdram  (NOLOAD) : { *(DLAY_MEMORY_SDRAM) }  > DLAY_SDRAM
    .revb_sdram  (NOLOAD) : { *(REVB_MEMORY_SDRAM) }  > REVB_SDRAM
    .drum_sdram  (NOLOAD) : { *(DRUM_MEMORY_SDRAM) }  > DRUM_SDRAM
    .loop_sdram  (NOLOAD) : { *(LOOP_MEMORY_SDRAM) }  > LOOP_SDRAM

    /* LCD VRAM (non-cacheable SDRAM at 0x81D00000) */
    .lcd_vram (NOLOAD) : ALIGN(64)
    {
        *(NonCacheable3.init)
        *(NonCacheable3)
        . = ALIGN(4);
    } > LCD_VRAM_SDRAM

    /DISCARD/ :
    {
        *(.ARM.attributes)
        *(.comment)
    }
}
