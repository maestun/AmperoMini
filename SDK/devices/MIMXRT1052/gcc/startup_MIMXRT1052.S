/* ------------------------------------------------------------------------- */
/*  @file:    startup_MIMXRT1052.S                                           */
/*  @purpose: CMSIS Cortex-M7 Core Device Startup File (GNU AS)              */
/*            MIMXRT1052                                                     */
/* ------------------------------------------------------------------------- */
/*
 * Copyright 1997-2016 Freescale Semiconductor, Inc.
 * Copyright 2016-2017 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 */

    .syntax unified
    .arch armv7e-m
    .thumb

    .section .isr_vector, "a"
    .align 2
    .globl __Vectors
    .globl __Vectors_End
    .globl __Vectors_Size
__Vectors:
    .long   __StackTop                                      /* Top of Stack */
    .long   Reset_Handler                                   /* Reset Handler */
    .long   NMI_Handler                                     /* NMI Handler */
    .long   HardFault_Handler                               /* Hard Fault Handler */
    .long   MemManage_Handler                               /* MPU Fault Handler */
    .long   BusFault_Handler                                /* Bus Fault Handler */
    .long   UsageFault_Handler                              /* Usage Fault Handler */
    .long   0                                               /* Reserved */
    .long   0                                               /* Reserved */
    .long   0                                               /* Reserved */
    .long   0                                               /* Reserved */
    .long   SVC_Handler                                     /* SVCall Handler */
    .long   DebugMon_Handler                                /* Debug Monitor Handler */
    .long   0                                               /* Reserved */
    .long   PendSV_Handler                                  /* PendSV Handler */
    .long   SysTick_Handler                                 /* SysTick Handler */

    /* External Interrupts */
    .long   DMA0_DMA16_IRQHandler                           /* DMA channel 0/16 transfer complete */
    .long   DMA1_DMA17_IRQHandler                           /* DMA channel 1/17 transfer complete */
    .long   DMA2_DMA18_IRQHandler                           /* DMA channel 2/18 transfer complete */
    .long   DMA3_DMA19_IRQHandler                           /* DMA channel 3/19 transfer complete */
    .long   DMA4_DMA20_IRQHandler                           /* DMA channel 4/20 transfer complete */
    .long   DMA5_DMA21_IRQHandler                           /* DMA channel 5/21 transfer complete */
    .long   DMA6_DMA22_IRQHandler                           /* DMA channel 6/22 transfer complete */
    .long   DMA7_DMA23_IRQHandler                           /* DMA channel 7/23 transfer complete */
    .long   DMA8_DMA24_IRQHandler                           /* DMA channel 8/24 transfer complete */
    .long   DMA9_DMA25_IRQHandler                           /* DMA channel 9/25 transfer complete */
    .long   DMA10_DMA26_IRQHandler                          /* DMA channel 10/26 transfer complete */
    .long   DMA11_DMA27_IRQHandler                          /* DMA channel 11/27 transfer complete */
    .long   DMA12_DMA28_IRQHandler                          /* DMA channel 12/28 transfer complete */
    .long   DMA13_DMA29_IRQHandler                          /* DMA channel 13/29 transfer complete */
    .long   DMA14_DMA30_IRQHandler                          /* DMA channel 14/30 transfer complete */
    .long   DMA15_DMA31_IRQHandler                          /* DMA channel 15/31 transfer complete */
    .long   DMA_ERROR_IRQHandler                            /* DMA error interrupt channels 0-15 / 16-31 */
    .long   CTI0_ERROR_IRQHandler                           /* CTI0_Error */
    .long   CTI1_ERROR_IRQHandler                           /* CTI1_Error */
    .long   CORE_IRQHandler                                 /* CorePlatform exception IRQ */
    .long   LPUART1_IRQHandler                              /* LPUART1 TX interrupt and RX interrupt */
    .long   LPUART2_IRQHandler                              /* LPUART2 TX interrupt and RX interrupt */
    .long   LPUART3_IRQHandler                              /* LPUART3 TX interrupt and RX interrupt */
    .long   LPUART4_IRQHandler                              /* LPUART4 TX interrupt and RX interrupt */
    .long   LPUART5_IRQHandler                              /* LPUART5 TX interrupt and RX interrupt */
    .long   LPUART6_IRQHandler                              /* LPUART6 TX interrupt and RX interrupt */
    .long   LPUART7_IRQHandler                              /* LPUART7 TX interrupt and RX interrupt */
    .long   LPUART8_IRQHandler                              /* LPUART8 TX interrupt and RX interrupt */
    .long   LPI2C1_IRQHandler                               /* LPI2C1 interrupt */
    .long   LPI2C2_IRQHandler                               /* LPI2C2 interrupt */
    .long   LPI2C3_IRQHandler                               /* LPI2C3 interrupt */
    .long   LPI2C4_IRQHandler                               /* LPI2C4 interrupt */
    .long   LPSPI1_IRQHandler                               /* LPSPI1 single interrupt vector for all sources */
    .long   LPSPI2_IRQHandler                               /* LPSPI2 single interrupt vector for all sources */
    .long   LPSPI3_IRQHandler                               /* LPSPI3 single interrupt vector for all sources */
    .long   LPSPI4_IRQHandler                               /* LPSPI4 single interrupt vector for all sources */
    .long   CAN1_IRQHandler                                 /* CAN1 interrupt */
    .long   CAN2_IRQHandler                                 /* CAN2 interrupt */
    .long   FLEXRAM_IRQHandler                              /* FlexRAM address out of range Or access hit IRQ */
    .long   KPP_IRQHandler                                  /* Keypad interrupt */
    .long   TSC_DIG_IRQHandler                              /* TSC interrupt */
    .long   GPR_IRQ_IRQHandler                              /* GPR interrupt */
    .long   LCDIF_IRQHandler                                /* LCDIF interrupt */
    .long   CSI_IRQHandler                                  /* CSI interrupt */
    .long   PXP_IRQHandler                                  /* PXP interrupt */
    .long   WDOG2_IRQHandler                                /* WDOG2 interrupt */
    .long   SNVS_HP_WRAPPER_IRQHandler                      /* SRTC Consolidated Interrupt. Non TZ */
    .long   SNVS_HP_WRAPPER_TZ_IRQHandler                   /* SRTC Security Interrupt. TZ */
    .long   SNVS_LP_WRAPPER_IRQHandler                      /* ON-OFF button press shorter than 5 secs */
    .long   CSU_IRQHandler                                  /* CSU interrupt */
    .long   DCP_IRQHandler                                  /* DCP_IRQ interrupt */
    .long   DCP_VMI_IRQHandler                              /* DCP_VMI_IRQ interrupt */
    .long   Reserved68_IRQHandler                           /* Reserved interrupt */
    .long   TRNG_IRQHandler                                 /* TRNG interrupt */
    .long   SJC_IRQHandler                                  /* SJC interrupt */
    .long   BEE_IRQHandler                                  /* BEE interrupt */
    .long   SAI1_IRQHandler                                 /* SAI1 interrupt */
    .long   SAI2_IRQHandler                                 /* SAI2 interrupt */
    .long   SAI3_RX_IRQHandler                              /* SAI3 RX interrupt */
    .long   SAI3_TX_IRQHandler                              /* SAI3 TX interrupt */
    .long   SPDIF_IRQHandler                                /* SPDIF interrupt */
    .long   ANATOP_EVENT0_IRQHandler                        /* ANATOP interrupt */
    .long   ANATOP_EVENT1_IRQHandler                        /* ANATOP interrupt */
    .long   ANATOP_TAMP_LOW_HIGH_IRQHandler                 /* ANATOP interrupt */
    .long   ANATOP_TEMP_PANIC_IRQHandler                    /* ANATOP interrupt */
    .long   USB_PHY1_IRQHandler                             /* USBPHY (UTMI0), Interrupt */
    .long   USB_PHY2_IRQHandler                             /* USBPHY (UTMI1), Interrupt */
    .long   ADC1_IRQHandler                                 /* ADC1 interrupt */
    .long   ADC2_IRQHandler                                 /* ADC2 interrupt */
    .long   DCDC_IRQHandler                                 /* DCDC interrupt */
    .long   Reserved86_IRQHandler                           /* Reserved interrupt */
    .long   Reserved87_IRQHandler                           /* Reserved interrupt */
    .long   GPIO1_INT0_IRQHandler                           /* Active HIGH Interrupt from INT0 from GPIO */
    .long   GPIO1_INT1_IRQHandler                           /* Active HIGH Interrupt from INT1 from GPIO */
    .long   GPIO1_INT2_IRQHandler                           /* Active HIGH Interrupt from INT2 from GPIO */
    .long   GPIO1_INT3_IRQHandler                           /* Active HIGH Interrupt from INT3 from GPIO */
    .long   GPIO1_INT4_IRQHandler                           /* Active HIGH Interrupt from INT4 from GPIO */
    .long   GPIO1_INT5_IRQHandler                           /* Active HIGH Interrupt from INT5 from GPIO */
    .long   GPIO1_INT6_IRQHandler                           /* Active HIGH Interrupt from INT6 from GPIO */
    .long   GPIO1_INT7_IRQHandler                           /* Active HIGH Interrupt from INT7 from GPIO */
    .long   GPIO1_Combined_0_15_IRQHandler                  /* Combined interrupt indication for GPIO1 0..15 */
    .long   GPIO1_Combined_16_31_IRQHandler                 /* Combined interrupt indication for GPIO1 16..31 */
    .long   GPIO2_Combined_0_15_IRQHandler                  /* Combined interrupt indication for GPIO2 0..15 */
    .long   GPIO2_Combined_16_31_IRQHandler                 /* Combined interrupt indication for GPIO2 16..31 */
    .long   GPIO3_Combined_0_15_IRQHandler                  /* Combined interrupt indication for GPIO3 0..15 */
    .long   GPIO3_Combined_16_31_IRQHandler                 /* Combined interrupt indication for GPIO3 16..31 */
    .long   GPIO4_Combined_0_15_IRQHandler                  /* Combined interrupt indication for GPIO4 0..15 */
    .long   GPIO4_Combined_16_31_IRQHandler                 /* Combined interrupt indication for GPIO4 16..31 */
    .long   GPIO5_Combined_0_15_IRQHandler                  /* Combined interrupt indication for GPIO5 0..15 */
    .long   GPIO5_Combined_16_31_IRQHandler                 /* Combined interrupt indication for GPIO5 16..31 */
    .long   FLEXIO1_IRQHandler                              /* FLEXIO1 interrupt */
    .long   FLEXIO2_IRQHandler                              /* FLEXIO2 interrupt */
    .long   WDOG1_IRQHandler                                /* WDOG1 interrupt */
    .long   RTWDOG_IRQHandler                               /* RTWDOG interrupt */
    .long   EWM_IRQHandler                                  /* EWM interrupt */
    .long   CCM_1_IRQHandler                                /* CCM IRQ1 interrupt */
    .long   CCM_2_IRQHandler                                /* CCM IRQ2 interrupt */
    .long   GPC_IRQHandler                                  /* GPC interrupt */
    .long   SRC_IRQHandler                                  /* SRC interrupt */
    .long   Reserved115_IRQHandler                          /* Reserved interrupt */
    .long   GPT1_IRQHandler                                 /* GPT1 interrupt */
    .long   GPT2_IRQHandler                                 /* GPT2 interrupt */
    .long   PWM1_0_IRQHandler                               /* PWM1 capture 0, compare 0, or reload 0 */
    .long   PWM1_1_IRQHandler                               /* PWM1 capture 1, compare 1, or reload 0 */
    .long   PWM1_2_IRQHandler                               /* PWM1 capture 2, compare 2, or reload 0 */
    .long   PWM1_3_IRQHandler                               /* PWM1 capture 3, compare 3, or reload 0 */
    .long   PWM1_FAULT_IRQHandler                           /* PWM1 fault or reload error interrupt */
    .long   Reserved123_IRQHandler                          /* Reserved interrupt */
    .long   FLEXSPI_IRQHandler                              /* FlexSPI0 interrupt */
    .long   SEMC_IRQHandler                                 /* SEMC interrupt */
    .long   USDHC1_IRQHandler                               /* USDHC1 interrupt */
    .long   USDHC2_IRQHandler                               /* USDHC2 interrupt */
    .long   USB_OTG2_IRQHandler                             /* USBO2 USB OTG2 */
    .long   USB_OTG1_IRQHandler                             /* USBO2 USB OTG1 */
    .long   ENET_IRQHandler                                 /* ENET interrupt */
    .long   ENET_1588_Timer_IRQHandler                      /* ENET_1588_Timer interrupt */
    .long   XBAR1_IRQ_0_1_IRQHandler                        /* XBAR1 interrupt */
    .long   XBAR1_IRQ_2_3_IRQHandler                        /* XBAR1 interrupt */
    .long   ADC_ETC_IRQ0_IRQHandler                         /* ADCETC IRQ0 interrupt */
    .long   ADC_ETC_IRQ1_IRQHandler                         /* ADCETC IRQ1 interrupt */
    .long   ADC_ETC_IRQ2_IRQHandler                         /* ADCETC IRQ2 interrupt */
    .long   ADC_ETC_ERROR_IRQ_IRQHandler                    /* ADCETC Error IRQ interrupt */
    .long   PIT_IRQHandler                                  /* PIT interrupt */
    .long   ACMP1_IRQHandler                                /* ACMP interrupt */
    .long   ACMP2_IRQHandler                                /* ACMP interrupt */
    .long   ACMP3_IRQHandler                                /* ACMP interrupt */
    .long   ACMP4_IRQHandler                                /* ACMP interrupt */
    .long   Reserved143_IRQHandler                          /* Reserved interrupt */
    .long   Reserved144_IRQHandler                          /* Reserved interrupt */
    .long   ENC1_IRQHandler                                 /* ENC1 interrupt */
    .long   ENC2_IRQHandler                                 /* ENC2 interrupt */
    .long   ENC3_IRQHandler                                 /* ENC3 interrupt */
    .long   ENC4_IRQHandler                                 /* ENC4 interrupt */
    .long   TMR1_IRQHandler                                 /* TMR1 interrupt */
    .long   TMR2_IRQHandler                                 /* TMR2 interrupt */
    .long   TMR3_IRQHandler                                 /* TMR3 interrupt */
    .long   TMR4_IRQHandler                                 /* TMR4 interrupt */
    .long   PWM2_0_IRQHandler                               /* PWM2 capture 0, compare 0, or reload 0 */
    .long   PWM2_1_IRQHandler                               /* PWM2 capture 1, compare 1, or reload 0 */
    .long   PWM2_2_IRQHandler                               /* PWM2 capture 2, compare 2, or reload 0 */
    .long   PWM2_3_IRQHandler                               /* PWM2 capture 3, compare 3, or reload 0 */
    .long   PWM2_FAULT_IRQHandler                           /* PWM2 fault or reload error interrupt */
    .long   PWM3_0_IRQHandler                               /* PWM3 capture 0, compare 0, or reload 0 */
    .long   PWM3_1_IRQHandler                               /* PWM3 capture 1, compare 1, or reload 0 */
    .long   PWM3_2_IRQHandler                               /* PWM3 capture 2, compare 2, or reload 0 */
    .long   PWM3_3_IRQHandler                               /* PWM3 capture 3, compare 3, or reload 0 */
    .long   PWM3_FAULT_IRQHandler                           /* PWM3 fault or reload error interrupt */
    .long   PWM4_0_IRQHandler                               /* PWM4 capture 0, compare 0, or reload 0 */
    .long   PWM4_1_IRQHandler                               /* PWM4 capture 1, compare 1, or reload 0 */
    .long   PWM4_2_IRQHandler                               /* PWM4 capture 2, compare 2, or reload 0 */
    .long   PWM4_3_IRQHandler                               /* PWM4 capture 3, compare 3, or reload 0 */
    .long   PWM4_FAULT_IRQHandler                           /* PWM4 fault or reload error interrupt */
    .long   Reserved168_IRQHandler                          /* Reserved interrupt */
    .long   Reserved169_IRQHandler                          /* Reserved interrupt */
    .long   Reserved170_IRQHandler                          /* Reserved interrupt */
    .long   Reserved171_IRQHandler                          /* Reserved interrupt */
    .long   Reserved172_IRQHandler                          /* Reserved interrupt */
    .long   Reserved173_IRQHandler                          /* Reserved interrupt */
    .long   SJC_ARM_DEBUG_IRQHandler                        /* SJC ARM debug interrupt */
    .long   NMI_WAKEUP_IRQHandler                           /* NMI wake up */
    .rept   79                                              /* 176..254 */
    .long   DefaultISR
    .endr
    .long   0xFFFFFFFF                                      /* Reserved for user TRIM value */

__Vectors_End:
    .equ    __Vectors_Size, __Vectors_End - __Vectors

/* ------------------------------------------------------------------------- */
/*  Reset Handler                                                            */
/* ------------------------------------------------------------------------- */
    .text
    .thumb
    .thumb_func
    .align 2
    .globl Reset_Handler
    .weak  Reset_Handler
    .type  Reset_Handler, %function
Reset_Handler:
    cpsid   i                           /* Mask interrupts */
    ldr     r0, =0xE000ED08             /* SCB->VTOR */
    ldr     r1, =__Vectors
    str     r1, [r0]
    ldr     r2, [r1]
    msr     msp, r2

    ldr     r0, =SystemInit
    blx     r0

    /* Copy initialized sections from __copy_table_start__ .. __copy_table_end__
     * Each entry: { src, dst, size_in_bytes }
     */
    ldr     r4, =__copy_table_start__
    ldr     r5, =__copy_table_end__
.L_copy_table_loop:
    cmp     r4, r5
    bhs     .L_copy_table_done
    ldr     r1, [r4, #0]                /* src */
    ldr     r2, [r4, #4]                /* dst */
    ldr     r3, [r4, #8]                /* size */
    adds    r4, r4, #12
    cmp     r1, r2
    beq     .L_copy_table_loop
    cmp     r3, #0
    beq     .L_copy_table_loop
.L_copy_word_loop:
    cmp     r3, #4
    blo     .L_copy_byte_loop
    ldr     r0, [r1], #4
    str     r0, [r2], #4
    subs    r3, r3, #4
    b       .L_copy_word_loop
.L_copy_byte_loop:
    cmp     r3, #0
    beq     .L_copy_table_loop
    ldrb    r0, [r1], #1
    strb    r0, [r2], #1
    subs    r3, r3, #1
    b       .L_copy_byte_loop
.L_copy_table_done:

    /* Zero uninitialized sections from __zero_table_start__ .. __zero_table_end__
     * Each entry: { dst, size_in_bytes }
     */
    ldr     r4, =__zero_table_start__
    ldr     r5, =__zero_table_end__
    movs    r0, #0
.L_zero_table_loop:
    cmp     r4, r5
    bhs     .L_zero_table_done
    ldr     r2, [r4, #0]                /* dst */
    ldr     r3, [r4, #4]                /* size */
    adds    r4, r4, #8
    cmp     r3, #0
    beq     .L_zero_table_loop
.L_zero_word_loop:
    cmp     r3, #4
    blo     .L_zero_byte_loop
    str     r0, [r2], #4
    subs    r3, r3, #4
    b       .L_zero_word_loop
.L_zero_byte_loop:
    cmp     r3, #0
    beq     .L_zero_table_loop
    strb    r0, [r2], #1
    subs    r3, r3, #1
    b       .L_zero_byte_loop
.L_zero_table_done:

    dsb
    isb
    cpsie   i                           /* Unmask interrupts */

    ldr     r0, =__libc_init_array
    blx     r0
    ldr     r0, =main
    blx     r0
.L_hang:
    b       .L_hang
    .pool
    .size Reset_Handler, . - Reset_Handler

/* ------------------------------------------------------------------------- */
/*  Default Exception Handlers                                               */
/* ------------------------------------------------------------------------- */
    .macro def_exception_handler name
    .align 1
    .thumb_func
    .weak \name
    .type \name, %function
\name:
    b .
    .size \name, . - \name
    .endm

    def_exception_handler NMI_Handler
    def_exception_handler HardFault_Handler
    def_exception_handler MemManage_Handler
    def_exception_handler BusFault_Handler
    def_exception_handler UsageFault_Handler
    def_exception_handler SVC_Handler
    def_exception_handler DebugMon_Handler
    def_exception_handler PendSV_Handler
    def_exception_handler SysTick_Handler

/* ------------------------------------------------------------------------- */
/*  Driver IRQ Trampolines (matching Keil startup_MIMXRT1052.s)              */
/* ------------------------------------------------------------------------- */
    .macro def_irq_trampoline irq_name, drv_name
    .align 1
    .thumb_func
    .weak \irq_name
    .type \irq_name, %function
\irq_name:
    ldr     r0, =\drv_name
    bx      r0
    .size \irq_name, . - \irq_name
    .endm

    def_irq_trampoline DMA0_DMA16_IRQHandler,       DMA0_DMA16_DriverIRQHandler
    def_irq_trampoline DMA1_DMA17_IRQHandler,       DMA1_DMA17_DriverIRQHandler
    def_irq_trampoline DMA2_DMA18_IRQHandler,       DMA2_DMA18_DriverIRQHandler
    def_irq_trampoline DMA3_DMA19_IRQHandler,       DMA3_DMA19_DriverIRQHandler
    def_irq_trampoline DMA4_DMA20_IRQHandler,       DMA4_DMA20_DriverIRQHandler
    def_irq_trampoline DMA5_DMA21_IRQHandler,       DMA5_DMA21_DriverIRQHandler
    def_irq_trampoline DMA6_DMA22_IRQHandler,       DMA6_DMA22_DriverIRQHandler
    def_irq_trampoline DMA7_DMA23_IRQHandler,       DMA7_DMA23_DriverIRQHandler
    def_irq_trampoline DMA8_DMA24_IRQHandler,       DMA8_DMA24_DriverIRQHandler
    def_irq_trampoline DMA9_DMA25_IRQHandler,       DMA9_DMA25_DriverIRQHandler
    def_irq_trampoline DMA10_DMA26_IRQHandler,      DMA10_DMA26_DriverIRQHandler
    def_irq_trampoline DMA11_DMA27_IRQHandler,      DMA11_DMA27_DriverIRQHandler
    def_irq_trampoline DMA12_DMA28_IRQHandler,      DMA12_DMA28_DriverIRQHandler
    def_irq_trampoline DMA13_DMA29_IRQHandler,      DMA13_DMA29_DriverIRQHandler
    def_irq_trampoline DMA14_DMA30_IRQHandler,      DMA14_DMA30_DriverIRQHandler
    def_irq_trampoline DMA15_DMA31_IRQHandler,      DMA15_DMA31_DriverIRQHandler
    def_irq_trampoline DMA_ERROR_IRQHandler,        DMA_ERROR_DriverIRQHandler
    def_irq_trampoline LPUART1_IRQHandler,          LPUART1_DriverIRQHandler
    def_irq_trampoline LPUART2_IRQHandler,          LPUART2_DriverIRQHandler
    def_irq_trampoline LPUART3_IRQHandler,          LPUART3_DriverIRQHandler
    def_irq_trampoline LPUART4_IRQHandler,          LPUART4_DriverIRQHandler
    def_irq_trampoline LPUART5_IRQHandler,          LPUART5_DriverIRQHandler
    def_irq_trampoline LPUART6_IRQHandler,          LPUART6_DriverIRQHandler
    def_irq_trampoline LPUART7_IRQHandler,          LPUART7_DriverIRQHandler
    def_irq_trampoline LPUART8_IRQHandler,          LPUART8_DriverIRQHandler
    def_irq_trampoline LPI2C1_IRQHandler,           LPI2C1_DriverIRQHandler
    def_irq_trampoline LPI2C2_IRQHandler,           LPI2C2_DriverIRQHandler
    def_irq_trampoline LPI2C3_IRQHandler,           LPI2C3_DriverIRQHandler
    def_irq_trampoline LPI2C4_IRQHandler,           LPI2C4_DriverIRQHandler
    def_irq_trampoline LPSPI1_IRQHandler,           LPSPI1_DriverIRQHandler
    def_irq_trampoline LPSPI2_IRQHandler,           LPSPI2_DriverIRQHandler
    def_irq_trampoline LPSPI3_IRQHandler,           LPSPI3_DriverIRQHandler
    def_irq_trampoline LPSPI4_IRQHandler,           LPSPI4_DriverIRQHandler
    def_irq_trampoline CAN1_IRQHandler,             CAN1_DriverIRQHandler
    def_irq_trampoline CAN2_IRQHandler,             CAN2_DriverIRQHandler
    def_irq_trampoline SAI1_IRQHandler,             SAI1_DriverIRQHandler
    def_irq_trampoline SAI2_IRQHandler,             SAI2_DriverIRQHandler
    def_irq_trampoline SAI3_RX_IRQHandler,          SAI3_RX_DriverIRQHandler
    def_irq_trampoline SAI3_TX_IRQHandler,          SAI3_TX_DriverIRQHandler
    def_irq_trampoline SPDIF_IRQHandler,            SPDIF_DriverIRQHandler
    def_irq_trampoline FLEXIO1_IRQHandler,          FLEXIO1_DriverIRQHandler
    def_irq_trampoline FLEXIO2_IRQHandler,          FLEXIO2_DriverIRQHandler
    def_irq_trampoline FLEXSPI_IRQHandler,          FLEXSPI_DriverIRQHandler
    def_irq_trampoline USDHC1_IRQHandler,           USDHC1_DriverIRQHandler
    def_irq_trampoline USDHC2_IRQHandler,           USDHC2_DriverIRQHandler
    def_irq_trampoline ENET_IRQHandler,             ENET_DriverIRQHandler
    def_irq_trampoline ENET_1588_Timer_IRQHandler,  ENET_1588_Timer_DriverIRQHandler

/* ------------------------------------------------------------------------- */
/*  Default Handler & Weak Aliases                                           */
/* ------------------------------------------------------------------------- */
    .align 1
    .thumb_func
    .weak  DefaultISR
    .type  DefaultISR, %function
DefaultISR:
    b       DefaultISR
    .size DefaultISR, . - DefaultISR

    .macro def_irq_default name
    .weak \name
    .set  \name, DefaultISR
    .endm

    def_irq_default DMA0_DMA16_DriverIRQHandler
    def_irq_default DMA1_DMA17_DriverIRQHandler
    def_irq_default DMA2_DMA18_DriverIRQHandler
    def_irq_default DMA3_DMA19_DriverIRQHandler
    def_irq_default DMA4_DMA20_DriverIRQHandler
    def_irq_default DMA5_DMA21_DriverIRQHandler
    def_irq_default DMA6_DMA22_DriverIRQHandler
    def_irq_default DMA7_DMA23_DriverIRQHandler
    def_irq_default DMA8_DMA24_DriverIRQHandler
    def_irq_default DMA9_DMA25_DriverIRQHandler
    def_irq_default DMA10_DMA26_DriverIRQHandler
    def_irq_default DMA11_DMA27_DriverIRQHandler
    def_irq_default DMA12_DMA28_DriverIRQHandler
    def_irq_default DMA13_DMA29_DriverIRQHandler
    def_irq_default DMA14_DMA30_DriverIRQHandler
    def_irq_default DMA15_DMA31_DriverIRQHandler
    def_irq_default DMA_ERROR_DriverIRQHandler
    def_irq_default CTI0_ERROR_IRQHandler
    def_irq_default CTI1_ERROR_IRQHandler
    def_irq_default CORE_IRQHandler
    def_irq_default LPUART1_DriverIRQHandler
    def_irq_default LPUART2_DriverIRQHandler
    def_irq_default LPUART3_DriverIRQHandler
    def_irq_default LPUART4_DriverIRQHandler
    def_irq_default LPUART5_DriverIRQHandler
    def_irq_default LPUART6_DriverIRQHandler
    def_irq_default LPUART7_DriverIRQHandler
    def_irq_default LPUART8_DriverIRQHandler
    def_irq_default LPI2C1_DriverIRQHandler
    def_irq_default LPI2C2_DriverIRQHandler
    def_irq_default LPI2C3_DriverIRQHandler
    def_irq_default LPI2C4_DriverIRQHandler
    def_irq_default LPSPI1_DriverIRQHandler
    def_irq_default LPSPI2_DriverIRQHandler
    def_irq_default LPSPI3_DriverIRQHandler
    def_irq_default LPSPI4_DriverIRQHandler
    def_irq_default CAN1_DriverIRQHandler
    def_irq_default CAN2_DriverIRQHandler
    def_irq_default FLEXRAM_IRQHandler
    def_irq_default KPP_IRQHandler
    def_irq_default TSC_DIG_IRQHandler
    def_irq_default GPR_IRQ_IRQHandler
    def_irq_default LCDIF_IRQHandler
    def_irq_default CSI_IRQHandler
    def_irq_default PXP_IRQHandler
    def_irq_default WDOG2_IRQHandler
    def_irq_default SNVS_HP_WRAPPER_IRQHandler
    def_irq_default SNVS_HP_WRAPPER_TZ_IRQHandler
    def_irq_default SNVS_LP_WRAPPER_IRQHandler
    def_irq_default CSU_IRQHandler
    def_irq_default DCP_IRQHandler
    def_irq_default DCP_VMI_IRQHandler
    def_irq_default Reserved68_IRQHandler
    def_irq_default TRNG_IRQHandler
    def_irq_default SJC_IRQHandler
    def_irq_default BEE_IRQHandler
    def_irq_default SAI1_DriverIRQHandler
    def_irq_default SAI2_DriverIRQHandler
    def_irq_default SAI3_RX_DriverIRQHandler
    def_irq_default SAI3_TX_DriverIRQHandler
    def_irq_default SPDIF_DriverIRQHandler
    def_irq_default ANATOP_EVENT0_IRQHandler
    def_irq_default ANATOP_EVENT1_IRQHandler
    def_irq_default ANATOP_TAMP_LOW_HIGH_IRQHandler
    def_irq_default ANATOP_TEMP_PANIC_IRQHandler
    def_irq_default USB_PHY1_IRQHandler
    def_irq_default USB_PHY2_IRQHandler
    def_irq_default ADC1_IRQHandler
    def_irq_default ADC2_IRQHandler
    def_irq_default DCDC_IRQHandler
    def_irq_default Reserved86_IRQHandler
    def_irq_default Reserved87_IRQHandler
    def_irq_default GPIO1_INT0_IRQHandler
    def_irq_default GPIO1_INT1_IRQHandler
    def_irq_default GPIO1_INT2_IRQHandler
    def_irq_default GPIO1_INT3_IRQHandler
    def_irq_default GPIO1_INT4_IRQHandler
    def_irq_default GPIO1_INT5_IRQHandler
    def_irq_default GPIO1_INT6_IRQHandler
    def_irq_default GPIO1_INT7_IRQHandler
    def_irq_default GPIO1_Combined_0_15_IRQHandler
    def_irq_default GPIO1_Combined_16_31_IRQHandler
    def_irq_default GPIO2_Combined_0_15_IRQHandler
    def_irq_default GPIO2_Combined_16_31_IRQHandler
    def_irq_default GPIO3_Combined_0_15_IRQHandler
    def_irq_default GPIO3_Combined_16_31_IRQHandler
    def_irq_default GPIO4_Combined_0_15_IRQHandler
    def_irq_default GPIO4_Combined_16_31_IRQHandler
    def_irq_default GPIO5_Combined_0_15_IRQHandler
    def_irq_default GPIO5_Combined_16_31_IRQHandler
    def_irq_default FLEXIO1_DriverIRQHandler
    def_irq_default FLEXIO2_DriverIRQHandler
    def_irq_default WDOG1_IRQHandler
    def_irq_default RTWDOG_IRQHandler
    def_irq_default EWM_IRQHandler
    def_irq_default CCM_1_IRQHandler
    def_irq_default CCM_2_IRQHandler
    def_irq_default GPC_IRQHandler
    def_irq_default SRC_IRQHandler
    def_irq_default Reserved115_IRQHandler
    def_irq_default GPT1_IRQHandler
    def_irq_default GPT2_IRQHandler
    def_irq_default PWM1_0_IRQHandler
    def_irq_default PWM1_1_IRQHandler
    def_irq_default PWM1_2_IRQHandler
    def_irq_default PWM1_3_IRQHandler
    def_irq_default PWM1_FAULT_IRQHandler
    def_irq_default Reserved123_IRQHandler
    def_irq_default FLEXSPI_DriverIRQHandler
    def_irq_default SEMC_IRQHandler
    def_irq_default USDHC1_DriverIRQHandler
    def_irq_default USDHC2_DriverIRQHandler
    def_irq_default USB_OTG2_IRQHandler
    def_irq_default USB_OTG1_IRQHandler
    def_irq_default ENET_DriverIRQHandler
    def_irq_default ENET_1588_Timer_DriverIRQHandler
    def_irq_default XBAR1_IRQ_0_1_IRQHandler
    def_irq_default XBAR1_IRQ_2_3_IRQHandler
    def_irq_default ADC_ETC_IRQ0_IRQHandler
    def_irq_default ADC_ETC_IRQ1_IRQHandler
    def_irq_default ADC_ETC_IRQ2_IRQHandler
    def_irq_default ADC_ETC_ERROR_IRQ_IRQHandler
    def_irq_default PIT_IRQHandler
    def_irq_default ACMP1_IRQHandler
    def_irq_default ACMP2_IRQHandler
    def_irq_default ACMP3_IRQHandler
    def_irq_default ACMP4_IRQHandler
    def_irq_default Reserved143_IRQHandler
    def_irq_default Reserved144_IRQHandler
    def_irq_default ENC1_IRQHandler
    def_irq_default ENC2_IRQHandler
    def_irq_default ENC3_IRQHandler
    def_irq_default ENC4_IRQHandler
    def_irq_default TMR1_IRQHandler
    def_irq_default TMR2_IRQHandler
    def_irq_default TMR3_IRQHandler
    def_irq_default TMR4_IRQHandler
    def_irq_default PWM2_0_IRQHandler
    def_irq_default PWM2_1_IRQHandler
    def_irq_default PWM2_2_IRQHandler
    def_irq_default PWM2_3_IRQHandler
    def_irq_default PWM2_FAULT_IRQHandler
    def_irq_default PWM3_0_IRQHandler
    def_irq_default PWM3_1_IRQHandler
    def_irq_default PWM3_2_IRQHandler
    def_irq_default PWM3_3_IRQHandler
    def_irq_default PWM3_FAULT_IRQHandler
    def_irq_default PWM4_0_IRQHandler
    def_irq_default PWM4_1_IRQHandler
    def_irq_default PWM4_2_IRQHandler
    def_irq_default PWM4_3_IRQHandler
    def_irq_default PWM4_FAULT_IRQHandler
    def_irq_default Reserved168_IRQHandler
    def_irq_default Reserved169_IRQHandler
    def_irq_default Reserved170_IRQHandler
    def_irq_default Reserved171_IRQHandler
    def_irq_default Reserved172_IRQHandler
    def_irq_default Reserved173_IRQHandler
    def_irq_default SJC_ARM_DEBUG_IRQHandler
    def_irq_default NMI_WAKEUP_IRQHandler

    .end
