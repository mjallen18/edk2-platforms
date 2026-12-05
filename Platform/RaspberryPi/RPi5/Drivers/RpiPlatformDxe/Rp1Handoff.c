/** @file
 * Prepare RP1 for the OS: PCI hand-off for a device-tree OS, and the
 * interrupt routing and pin functions an ACPI Linux needs.
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 **/

#include "Rp1Handoff.h"

#include <IndustryStandard/Bcm2712.h>
#include <IndustryStandard/Bcm2712Pcie.h>
#include <IndustryStandard/Pci.h>
#include <Library/IoLib.h>
#include <Rp1.h>

VOID
Rp1PrepareForFdtBoot (
  VOID
  )
{
  UINTN   PcieBase;
  UINTN   ConfigBase;
  UINT32  BusNumbers;
  UINT32  ConfigIndex;
  UINT32  LinkMask;
  UINT32  LinkStatus;
  UINTN   Index;

  PcieBase = BCM2712_BRCMSTB_PCIE2_BASE;
  LinkMask = PCIE_MISC_PCIE_STATUS_PCIE_DL_ACTIVE_MASK |
             PCIE_MISC_PCIE_STATUS_PCIE_PHYLINKUP_MASK;
  LinkStatus = MmioRead32 (PcieBase + PCIE_MISC_PCIE_STATUS);
  if ((LinkStatus == MAX_UINT32) || ((LinkStatus & LinkMask) != LinkMask)) {
    return;
  }

  BusNumbers = MmioRead32 (PcieBase + OFFSET_OF (PCI_TYPE01, Bridge.PrimaryBus));
  if ((BusNumbers == MAX_UINT32) || ((BusNumbers & 0xFF00) == 0)) {
    return;
  }

  // The fixed RP1 endpoint is device 0, function 0 on the secondary bus.
  // Direct MMIO avoids allocating or using boot-service protocol interfaces
  // during ExitBootServices. All firmware PCI consumers have stopped by now.
  ConfigIndex = MmioRead32 (PcieBase + PCIE_EXT_CFG_INDEX);
  MmioWrite32 (PcieBase + PCIE_EXT_CFG_INDEX, (BusNumbers & 0xFF00) << 12);
  ConfigBase = PcieBase + PCIE_EXT_CFG_DATA;
  if (MmioRead32 (ConfigBase) !=
      ((PCI_DEVICE_ID_RP1 << 16) | PCI_VENDOR_ID_RPILTD)) {
    MmioWrite32 (PcieBase + PCIE_EXT_CFG_INDEX, ConfigIndex);
    return;
  }

  // Keep the link and RP1 configuration alive while releasing UEFI addresses.
  // RP1's class and BAR geometry are initialized by the platform firmware;
  // this handoff must not request a fundamental reset of the endpoint.
  // Disable DMA and address decoding BEFORE changing any endpoint BAR.
  MmioAnd16 (
    ConfigBase + OFFSET_OF (PCI_TYPE00, Hdr.Command),
    (UINT16)~(EFI_PCI_COMMAND_IO_SPACE |
              EFI_PCI_COMMAND_MEMORY_SPACE |
              EFI_PCI_COMMAND_BUS_MASTER)
    );
  for (Index = 0; Index < 3; Index++) {
    // RP1 has three 32-bit memory BARs (16 KiB, 4 MiB and 64 KiB).
    MmioWrite32 (ConfigBase + OFFSET_OF (PCI_TYPE00, Device.Bar) +
                 Index * sizeof (UINT32), 0);
  }

  // UEFI and the supplied DT use different PCI bus address translations.
  // Close the bridge windows so Linux assigns the complete hierarchy again.
  MmioAnd16 (
    PcieBase + OFFSET_OF (PCI_TYPE01, Hdr.Command),
    (UINT16)~(EFI_PCI_COMMAND_IO_SPACE |
              EFI_PCI_COMMAND_MEMORY_SPACE |
              EFI_PCI_COMMAND_BUS_MASTER)
    );
  MmioWrite16 (PcieBase + OFFSET_OF (PCI_TYPE01, Bridge.MemoryBase), 0xFFF0);
  MmioWrite16 (PcieBase + OFFSET_OF (PCI_TYPE01, Bridge.MemoryLimit), 0);
  MmioWrite16 (PcieBase + OFFSET_OF (PCI_TYPE01, Bridge.PrefetchableMemoryBase), 0xFFF0);
  MmioWrite16 (PcieBase + OFFSET_OF (PCI_TYPE01, Bridge.PrefetchableMemoryLimit), 0);
  MmioWrite32 (PcieBase + OFFSET_OF (PCI_TYPE01, Bridge.PrefetchableBaseUpper32), 0);
  MmioWrite32 (PcieBase + OFFSET_OF (PCI_TYPE01, Bridge.PrefetchableLimitUpper32), 0);
  MmioWrite8 (PcieBase + OFFSET_OF (PCI_TYPE01, Bridge.IoBase), 0xF0);
  MmioWrite8 (PcieBase + OFFSET_OF (PCI_TYPE01, Bridge.IoLimit), 0);
  MmioWrite16 (PcieBase + OFFSET_OF (PCI_TYPE01, Bridge.IoBaseUpper16), 0);
  MmioWrite16 (PcieBase + OFFSET_OF (PCI_TYPE01, Bridge.IoLimitUpper16), 0);
  // Drop bus routing last, after all endpoint accesses have completed.
  MmioWrite32 (PcieBase + OFFSET_OF (PCI_TYPE01, Bridge.PrimaryBus),
               BusNumbers & 0xFF000000);
  MmioWrite32 (PcieBase + PCIE_EXT_CFG_INDEX, ConfigIndex);
}

//
// Under ACPI nothing in Linux routes RP1 interrupts or selects pin functions
// (the devicetree pinctrl states and the RP1 MFD driver do that on DT
// boots), and Windows' rp1-service does its own. So for an ACPI Linux:
// enable the RP1 PCIe MSI-X vectors of the devices the ACPI tables describe
// for Linux, and route I2C1 (GPIO2 SDA, GPIO3 SCL: function 3) with the
// 12 mA drive and pull-up of the upstream RP1 I2C pin states. Other header
// pins are left to the OS.
//
// Ported from mjallen18/edk2-platforms 1fa981f7db (Rp1BusDxe.c).
//
#define RP1_GPIO_FUNCSEL_MASK  0x0000001f
#define RP1_GPIO_OUTOVER_MASK  0x00003000
#define RP1_GPIO_OEOVER_MASK   0x0000c000
#define RP1_GPIO_INOVER_MASK   0x00030000
#define RP1_GPIO_FSEL_I2C1     0x03

#define RP1_PAD_PULL_MASK      0x0000000c
#define RP1_PAD_IN_ENABLE      0x00000040
#define RP1_PAD_OUT_DISABLE    0x00000080
#define RP1_PAD_DRIVE_MASK     0x00000030
#define RP1_PAD_DRIVE_12MA     0x00000030
#define RP1_PAD_PULL_UP        0x00000008

#define RP1_I2C1_SDA_PIN       2
#define RP1_I2C1_SCL_PIN       3

STATIC
VOID
Rp1SetBank0PinFunction (
  IN EFI_PHYSICAL_ADDRESS  Base,
  IN UINT32                Pin,
  IN UINT32                Function
  )
{
  UINT32  Ctrl;
  UINT32  Pad;

  Pad  = MmioRead32 (Base + RP1_PADS_BANK0_BASE + 0x04 + (Pin * 4));
  Pad &= ~(RP1_PAD_PULL_MASK | RP1_PAD_DRIVE_MASK | RP1_PAD_OUT_DISABLE);
  Pad |= RP1_PAD_IN_ENABLE | RP1_PAD_DRIVE_12MA | RP1_PAD_PULL_UP;
  MmioWrite32 (Base + RP1_PADS_BANK0_BASE + 0x04 + (Pin * 4), Pad);

  Ctrl  = MmioRead32 (Base + RP1_IO_BANK0_BASE + 0x04 + (Pin * 8));
  Ctrl &= ~(RP1_GPIO_FUNCSEL_MASK | RP1_GPIO_OUTOVER_MASK |
            RP1_GPIO_OEOVER_MASK | RP1_GPIO_INOVER_MASK);
  Ctrl |= Function;
  MmioWrite32 (Base + RP1_IO_BANK0_BASE + 0x04 + (Pin * 8), Ctrl);
}

VOID
Rp1PrepareForAcpiLinuxBoot (
  IN EFI_PHYSICAL_ADDRESS  PeripheralBase
  )
{
  UINTN         Index;
  STATIC CONST  UINT32  Interrupts[] = {
    RP1_INT_ETH,
    RP1_INT_I2C1,
    RP1_INT_IO_BANK0,
    RP1_INT_IO_BANK1,
    RP1_INT_IO_BANK2,
  };

  if (PeripheralBase == 0) {
    return;
  }

  for (Index = 0; Index < ARRAY_SIZE (Interrupts); Index++) {
    MmioWrite32 (
      PeripheralBase + RP1_PCIE_REG_SET + RP1_PCIE_MSIX_CFG (Interrupts[Index]),
      RP1_PCIE_MSIX_CFG_ENABLE
      );
  }

  Rp1SetBank0PinFunction (PeripheralBase, RP1_I2C1_SDA_PIN, RP1_GPIO_FSEL_I2C1);
  Rp1SetBank0PinFunction (PeripheralBase, RP1_I2C1_SCL_PIN, RP1_GPIO_FSEL_I2C1);
}
