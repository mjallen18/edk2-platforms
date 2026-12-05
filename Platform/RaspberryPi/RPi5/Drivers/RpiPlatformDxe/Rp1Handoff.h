/** @file
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 **/

#ifndef RP1_HANDOFF_H_
#define RP1_HANDOFF_H_

#include <Uefi.h>

VOID
Rp1PrepareForFdtBoot (
  VOID
  );

VOID
Rp1PrepareForAcpiLinuxBoot (
  IN EFI_PHYSICAL_ADDRESS  PeripheralBase
  );

#endif
