// uses-cert: stamp-file GOLD A87C-9979-3C7B-EA67
/// @file
/// Charge profile of the board (batteria/02-analisi-piano.md, 2.b). Values
/// only, so that every number has one name. The charge voltage limit is
/// Michele's decision of 24/12 ("Il limite mettilo quando vuoi"), plan
/// batteria/04-limite-carica-4v11.md.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "power/bq25896_registers.hpp"

namespace power {

/// Charge voltage limit VREG, below the factory 4.208 V so that the cell
/// lasts longer.
constexpr core::Voltage<core::mV> kChargeVoltageLimit{4112};

/// VREG code of kChargeVoltageLimit.
constexpr std::uint8_t kChargeVoltageCode = static_cast<std::uint8_t>(
    (kChargeVoltageLimit - kChargeVoltageBase).value() /
    kChargeVoltageStep.value());

static_assert((kChargeVoltageLimit - kChargeVoltageBase).value() %
                  kChargeVoltageStep.value() ==
              0);
static_assert(kChargeVoltageLimit >= kChargeVoltageBase);
static_assert(kChargeVoltageLimit <= kChargeVoltageFactory);

/// Pre-charge current, below BATLOWV (the factory value, now written).
constexpr core::Current<core::mA> kSafePrecharge{128};

/// Termination current: 0.04C of a 3000 mAh cell; the factory 256 mA
/// stops the charge early.
constexpr core::Current<core::mA> kSafeTermination{128};

/// IPRECHG code of kSafePrecharge.
constexpr std::uint8_t kSafePrechargeCode = static_cast<std::uint8_t>(
    (kSafePrecharge - kTermCurrentBase).value() / kTermCurrentStep.value());

/// ITERM code of kSafeTermination.
constexpr std::uint8_t kSafeTerminationCode = static_cast<std::uint8_t>(
    (kSafeTermination - kTermCurrentBase).value() /
    kTermCurrentStep.value());

}  // namespace power
