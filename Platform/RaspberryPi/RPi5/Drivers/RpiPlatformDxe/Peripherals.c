/** @file
 *
 *  Copyright (c) 2023-2024, Mario Bălănică <mariobalanica02@gmail.com>
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#include <Uefi.h>
#include <IndustryStandard/Bcm2712.h>
#include <IndustryStandard/Bcm2712Pinctrl.h>
#include <Library/Bcm2712GpioLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtLib.h>
#include <Library/FdtPlatformLib.h>
#include <Library/IoLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Protocol/BrcmStbSdhciDevice.h>

#include "Peripherals.h"
#include "ConfigTable.h"
#include "RpiPlatformDxe.h"

STATIC
EFI_STATUS
EFIAPI
SdControllerSetSignalingVoltage (
  IN BRCMSTB_SDHCI_DEVICE_PROTOCOL      *This,
  IN SD_MMC_SIGNALING_VOLTAGE           Voltage
  )
{
  // sd_io_1v8_reg
  GpioWrite (BCM2712_GIO_AON, 3, Voltage == SdMmcSignalingVoltage18);

  return EFI_SUCCESS;
}

STATIC BRCMSTB_SDHCI_DEVICE_PROTOCOL mSdController = {
  .HostAddress            = BCM2712_BRCMSTB_SDIO1_HOST_BASE,
  .CfgAddress             = BCM2712_BRCMSTB_SDIO1_CFG_BASE,
  .DmaType                = NonDiscoverableDeviceDmaTypeNonCoherent,
  .IsSlotRemovable        = TRUE,
  .SetSignalingVoltage    = SdControllerSetSignalingVoltage
};

STATIC
EFI_STATUS
EFIAPI
RegisterSdControllers (
  VOID
  )
{
  EFI_STATUS  Status;
  EFI_HANDLE  Handle = NULL;

  Status = gBS->InstallMultipleProtocolInterfaces (
                  &Handle,
                  &gBrcmStbSdhciDeviceProtocolGuid,
                  &mSdController,
                  NULL);
  ASSERT_EFI_ERROR (Status);

  return Status;
}

STATIC
EFI_STATUS
EFIAPI
InitGpioPinctrls (
  VOID
  )
{
  VOID     *Fdt;
  BOOLEAN  IsD0;

  Fdt = FdtPlatformGetBase ();
  if (Fdt == NULL) {
    return EFI_NOT_FOUND;
  }

  IsD0 = FdtNodeOffsetByCompatible (Fdt, -1, "brcm,bcm2712d0-pinctrl") >= 0;
  if ((!IsD0 && (FdtNodeOffsetByCompatible (Fdt, -1, "brcm,bcm2712-pinctrl") < 0)) ||
      (FdtNodeOffsetByCompatible (Fdt, -1, IsD0
        ? "brcm,bcm2712d0-aon-pinctrl" : "brcm,bcm2712-aon-pinctrl") < 0)) {
    DEBUG ((DEBUG_ERROR, "GPIO: missing or inconsistent BCM2712 pinctrl nodes\n"));
    return EFI_UNSUPPORTED;
  }

  GpioInitialize (IsD0);
  DEBUG ((DEBUG_INFO, "GPIO: using BCM2712 %a register layout\n", IsD0 ? "D0" : "C1"));

  // SD card detect
  GpioSetFunction (BCM2712_GIO_AON, 5, GIO_AON_PIN5_ALT_SD_CARD_G);
  GpioSetPull (BCM2712_GIO_AON, 5, BCM2712_GPIO_PIN_PULL_UP);

  // Route SDIO to Wi-Fi. D0 numbers the SD2 function differently.
  GpioSetFunction (BCM2712_GIO, 30, IsD0 ? GIO_D0_PIN30_ALT_SD2 : GIO_PIN30_ALT_SD2);
  GpioSetPull (BCM2712_GIO, 30, BCM2712_GPIO_PIN_PULL_NONE);
  GpioSetFunction (BCM2712_GIO, 31, IsD0 ? GIO_D0_PIN31_ALT_SD2 : GIO_PIN31_ALT_SD2);
  GpioSetPull (BCM2712_GIO, 31, BCM2712_GPIO_PIN_PULL_UP);
  GpioSetFunction (BCM2712_GIO, 32, IsD0 ? GIO_D0_PIN32_ALT_SD2 : GIO_PIN32_ALT_SD2);
  GpioSetPull (BCM2712_GIO, 32, BCM2712_GPIO_PIN_PULL_UP);
  GpioSetFunction (BCM2712_GIO, 33, IsD0 ? GIO_D0_PIN33_ALT_SD2 : GIO_PIN33_ALT_SD2);
  GpioSetPull (BCM2712_GIO, 33, BCM2712_GPIO_PIN_PULL_UP);
  GpioSetFunction (BCM2712_GIO, 34, IsD0 ? GIO_D0_PIN34_ALT_SD2 : GIO_PIN34_ALT_SD2);
  GpioSetPull (BCM2712_GIO, 34, BCM2712_GPIO_PIN_PULL_UP);
  GpioSetFunction (BCM2712_GIO, 35, IsD0 ? GIO_D0_PIN35_ALT_SD2 : GIO_PIN35_ALT_SD2);
  GpioSetPull (BCM2712_GIO, 35, BCM2712_GPIO_PIN_PULL_UP);

  // Route the Bluetooth UART (RTS, CTS, TXD, RXD), pulled as the devicetree
  // does. BT_ON (GPIO 29) stays as reset leaves it: the OS driver powers the
  // radio up, and must do so with RTS deasserted.
  GpioSetFunction (BCM2712_GIO, 24, IsD0 ? GIO_D0_PIN24_ALT_UART0 : GIO_PIN24_ALT_UART0);
  GpioSetPull (BCM2712_GIO, 24, BCM2712_GPIO_PIN_PULL_NONE);
  GpioSetFunction (BCM2712_GIO, 25, IsD0 ? GIO_D0_PIN25_ALT_UART0 : GIO_PIN25_ALT_UART0);
  GpioSetPull (BCM2712_GIO, 25, BCM2712_GPIO_PIN_PULL_UP);
  GpioSetFunction (BCM2712_GIO, 26, IsD0 ? GIO_D0_PIN26_ALT_UART0 : GIO_PIN26_ALT_UART0);
  GpioSetPull (BCM2712_GIO, 26, BCM2712_GPIO_PIN_PULL_NONE);
  GpioSetFunction (BCM2712_GIO, 27, IsD0 ? GIO_D0_PIN27_ALT_UART0 : GIO_PIN27_ALT_UART0);
  GpioSetPull (BCM2712_GIO, 27, BCM2712_GPIO_PIN_PULL_UP);

  // wl_on_reg
  GpioWrite (BCM2712_GIO, 28, TRUE);
  GpioSetDirection (BCM2712_GIO, 28, BCM2712_GPIO_PIN_OUTPUT);

  return EFI_SUCCESS;
}

//
// Bring up the Wi-Fi SDIO host's configuration block. ACPI points the host
// (SDC1) at a configuration device for the OS driver to program, but Linux's
// sdhci-acpi does not follow that reference, so firmware hands the host over
// ready: SD pin mode, card forced present (the chip is soldered down), and
// the 50 MHz strap overridden as Linux's sdhci-brcmstb does for UHS modes.
// CTRL and MAX_50MHZ_MODE are read-modify-written exactly as sdhci-brcmstb
// does on a devicetree boot; SD_PIN_SEL and CQ_CAPABILITY, which it leaves
// alone, get the values this platform's earlier firmware set.
//
// Nothing here talks to the Wi-Fi chip, so there is no need to wait for it
// to power up after WL_ON: the OS driver probes the host long after.
//
STATIC
VOID
InitWifiSdioHost (
  VOID
  )
{
  EFI_PHYSICAL_ADDRESS  Cfg;

  Cfg = BCM2712_BRCMSTB_SDIO2_CFG_BASE;

  MmioAndThenOr32 (
    Cfg + BCM2712_SDIO_CFG_SD_PIN_SEL,
    (UINT32)~BCM2712_SDIO_CFG_SD_PIN_SEL_MASK,
    BCM2712_SDIO_CFG_SD_PIN_SEL_SD
    );
  MmioAndThenOr32 (
    Cfg + BCM2712_SDIO_CFG_MAX_50MHZ_MODE,
    (UINT32)~BCM2712_SDIO_CFG_MAX_50MHZ_MODE_ENABLE,
    BCM2712_SDIO_CFG_MAX_50MHZ_MODE_STRAP_OVERRIDE
    );
  // Command queue timer clock: 200 in units of 1 MHz (multiplier 3).
  MmioWrite32 (
    Cfg + BCM2712_SDIO_CFG_CQ_CAPABILITY,
    (3U << BCM2712_SDIO_CFG_CQ_CAPABILITY_FMUL_SHIFT) | 200
    );
  MmioAndThenOr32 (
    Cfg + BCM2712_SDIO_CFG_CTRL,
    (UINT32)~BCM2712_SDIO_CFG_CTRL_SDCD_N_TEST_LEV,
    BCM2712_SDIO_CFG_CTRL_SDCD_N_TEST_EN
    );
}

BCM2712_PCIE_PLATFORM_PROTOCOL  mPciePlatform = {
  .Mem32BusBase = PCI_RESERVED_MEM32_BASE,
  .Mem32Size    = PCI_RESERVED_MEM32_SIZE,

  .Settings         = {
    [1] = { // Connector (configurable)
      .Enabled      = PCIE1_SETTINGS_ENABLED_DEFAULT,
      .MaxLinkSpeed = PCIE1_SETTINGS_MAX_LINK_SPEED_DEFAULT
    },
    [2] = { // RP1 (fixed)
      .Enabled      = TRUE,
      .MaxLinkSpeed = 2,
      .RcbMatchMps  = TRUE,
      .VdmToQosMap  = 0xbbaa9888
    }
  }
};

STATIC
EFI_STATUS
EFIAPI
RegisterPciePlatform (
  VOID
  )
{
  EFI_STATUS  Status;
  EFI_HANDLE  Handle = NULL;

  ASSERT_PROTOCOL_ALREADY_INSTALLED (NULL, &gBcm2712PciePlatformProtocolGuid);
  Status = gBS->InstallMultipleProtocolInterfaces (
                  &Handle,
                  &gBcm2712PciePlatformProtocolGuid,
                  &mPciePlatform,
                  NULL
                  );
  ASSERT_EFI_ERROR (Status);

  return Status;
}

EFI_STATUS
EFIAPI
SetupPeripherals (
  VOID
  )
{
  EFI_STATUS  Status;

  Status = InitGpioPinctrls ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  InitWifiSdioHost ();

  Status = RegisterSdControllers ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  return RegisterPciePlatform ();
}

VOID
EFIAPI
ApplyPeripheralVariables (
  VOID
  )
{
}

VOID
EFIAPI
SetupPeripheralVariables (
  VOID
  )
{
  EFI_STATUS                        Status;
  UINTN                             Size;
  BCM2712_PCIE_CONTROLLER_SETTINGS  Settings;

  //
  // Read into a scratch copy: GetVariable updates Size to the stored length,
  // which must not be fed back to SetVariable, and a short read would
  // otherwise leave the live settings half overwritten.
  //
  Size = sizeof (Settings);
  Status = gRT->GetVariable (L"Pcie1Settings",
                  &gRpiPlatformFormSetGuid,
                  NULL, &Size, &Settings);
  if (!EFI_ERROR (Status) && (Size == sizeof (Settings))) {
    mPciePlatform.Settings[1] = Settings;
    return;
  }

  //
  // Missing, or left over from an older layout - keep the compiled-in
  // defaults and rewrite the variable to match them.
  //
  Status = gRT->SetVariable (
                  L"Pcie1Settings",
                  &gRpiPlatformFormSetGuid,
                  EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS,
                  sizeof (mPciePlatform.Settings[1]),
                  &mPciePlatform.Settings[1]);
  ASSERT_EFI_ERROR (Status);
}
