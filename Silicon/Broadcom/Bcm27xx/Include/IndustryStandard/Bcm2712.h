/** @file
 *
 *  Copyright (c) 2023-2024, Mario Bălănică <mariobalanica02@gmail.com>
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#ifndef __BCM2712_H__
#define __BCM2712_H__

#define BCM2712_IO_BASE                                   0x1000000000
#define BCM2712_IO_LENGTH                                 0x1000000000

#define BCM2712_LEGACY_BUS_BASE                           0x107c000000
#define BCM2712_LEGACY_BUS_LENGTH                         0x4000000

#define BCM2712_PL011_UART0_BASE                          0x107d001000
#define BCM2712_PL011_LENGTH                              0x200

#define BCM2712_BRCMSTB_GIO_BASE                          0x107d508500
#define BCM2712_BRCMSTB_GIO_LENGTH                        0x40
#define BCM2712_BRCMSTB_GIO_AON_BASE                      0x107d517c00
#define BCM2712_BRCMSTB_GIO_AON_LENGTH                    0x40

#define BCM2712_PINCTRL_BASE                              0x107d504100
#define BCM2712_PINCTRL_LENGTH                            0x30
#define BCM2712_PINCTRL_AON_BASE                          0x107d510700
#define BCM2712_PINCTRL_AON_LENGTH                        0x20

#define BCM2712_BRCMSTB_SDIO1_HOST_BASE                   0x1000fff000
#define BCM2712_BRCMSTB_SDIO1_CFG_BASE                    0x1000fff400
#define BCM2712_BRCMSTB_SDIO2_HOST_BASE                   0x1001100000
#define BCM2712_BRCMSTB_SDIO2_CFG_BASE                    0x1001100400
#define BCM2712_BRCMSTB_SDIO_HOST_LENGTH                  0x260
#define BCM2712_BRCMSTB_SDIO_CFG_LENGTH                   0x200

//
// SDIO configuration block registers (at BCM2712_BRCMSTB_SDIOn_CFG_BASE)
//
#define BCM2712_SDIO_CFG_CTRL                             0x0
#define BCM2712_SDIO_CFG_CTRL_SDCD_N_TEST_EN              BIT31
#define BCM2712_SDIO_CFG_CTRL_SDCD_N_TEST_LEV             BIT30
#define BCM2712_SDIO_CFG_SD_PIN_SEL                       0x44
#define BCM2712_SDIO_CFG_SD_PIN_SEL_MASK                  (BIT1 | BIT0)
#define BCM2712_SDIO_CFG_SD_PIN_SEL_SD                    BIT1
#define BCM2712_SDIO_CFG_CQ_CAPABILITY                    0x4C
#define BCM2712_SDIO_CFG_CQ_CAPABILITY_FMUL_SHIFT         12
#define BCM2712_SDIO_CFG_MAX_50MHZ_MODE                   0x1AC
#define BCM2712_SDIO_CFG_MAX_50MHZ_MODE_STRAP_OVERRIDE    BIT31
#define BCM2712_SDIO_CFG_MAX_50MHZ_MODE_ENABLE            BIT0

#define BCM2712_BRCMSTB_PCIE0_BASE                        0x1000100000
#define BCM2712_BRCMSTB_PCIE0_CPU_MEM_BASE                0x1700000000
#define BCM2712_BRCMSTB_PCIE0_CPU_MEM64_BASE              0x1400000000
#define BCM2712_BRCMSTB_PCIE1_BASE                        0x1000110000
#define BCM2712_BRCMSTB_PCIE1_CPU_MEM_BASE                0x1b00000000
#define BCM2712_BRCMSTB_PCIE1_CPU_MEM64_BASE              0x1800000000
#define BCM2712_BRCMSTB_PCIE2_BASE                        0x1000120000
#define BCM2712_BRCMSTB_PCIE2_CPU_MEM_BASE                0x1f00000000
#define BCM2712_BRCMSTB_PCIE2_CPU_MEM64_BASE              0x1c00000000
#define BCM2712_BRCMSTB_PCIE_LENGTH                       0x9310
#define BCM2712_BRCMSTB_PCIE_MEM_SIZE                     0xfffffffc
#define BCM2712_BRCMSTB_PCIE_MEM64_SIZE                   0x300000000
#define BCM2712_BRCMSTB_PCIE_COUNT                        3

//
// Blocks the Linux-only ACPI devices describe (LinuxOnly.asi).
//
#define BCM2712_FW_MAILBOX_BASE                           0x107c013880
#define BCM2712_FW_MAILBOX_LENGTH                         0x40
#define BCM2712_PM_BASE                                   0x107d200000
//
// The range PM00 claims for Windows: WDT0 must claim exactly this. A larger
// claim from the same base makes Linux nest PM00 inside it and refuse the
// bcm2835-pm request (-EBUSY), so the watchdog never registers. It covers the
// watchdog registers (0x1c-0x24) and PM_GRAFX_2712 (0x304) V3D0 uses.
//
#define BCM2712_PM_LENGTH                                 0x308
#define BCM2712_AVS_MONITOR_BASE                          0x107d542000
#define BCM2712_AVS_MONITOR_LENGTH                        0xF00
#define BCM2712_AVS_MONITOR_TEMP_STATUS_OFFSET            0x200
#define BCM2712_AVS_MONITOR_TEMP_VALID_MASK               0x00010400
#define BCM2712_AVS_MONITOR_TEMP_DATA_MASK                0x000003FF
#define BCM2712_AVS_MONITOR_TEMP_OFFSET_MC                450000
#define BCM2712_AVS_MONITOR_TEMP_SLOPE_MC                 550
#define BCM2712_V3D_HUB_BASE                              0x1002000000
#define BCM2712_V3D_HUB_LENGTH                            0x4000
#define BCM2712_V3D_CORE0_BASE                            0x1002008000
#define BCM2712_V3D_CORE0_LENGTH                          0x6000
#define BCM2712_V3D_SMS_BASE                              0x1002030800
#define BCM2712_V3D_SMS_LENGTH                            0x700
#define BCM2712_V3D_CORE_INTERRUPT                        281   // GIC_SPI 249 + 32
#define BCM2712_V3D_HUB_INTERRUPT                         282   // GIC_SPI 250 + 32

#endif // __BCM2712_H__
