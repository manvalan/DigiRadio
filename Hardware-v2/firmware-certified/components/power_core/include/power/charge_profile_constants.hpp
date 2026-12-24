// uses-cert: stamp-file GOLD 081D-DE55-8943-7313
/// @file
/// Charge profile of the board (batteria/02-analisi-piano.md, 2.b). Values
/// only, so that every number has one name. VREG is not here: the factory
/// value (4.208 V) stays until a datasheet of the fitted cell confirms it
/// (condition 2 of the Architect, 24/12).
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "power/bq25896_registers.hpp"

namespace power {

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
