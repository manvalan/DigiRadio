// uses-cert: stamp-file GOLD F416-F184-DAF2-38D1
/// @file
/// The calculations of the calibration: pure functions.
#pragma once

#include <expected>
#include <span>

#include "core/quantity.hpp"
#include "radio/crystal_types.hpp"
#include "radio/fm_signal.hpp"
#include "radio/xtal_error.hpp"

namespace radio {

/// A frequency error, or why there is none.
using OffsetResult = std::expected<core::Deviation<core::ppm>, XtalError>;

/// The error of one station: the mean of the good readings without the
/// highest and the lowest ones. WeakSignal with fewer than kMinGoodSamples
/// good readings, Unstable when those kept spread too much. At most
/// kOffsetSamples readings are used.
[[nodiscard]] OffsetResult estimateOffset(
    std::span<const FmSignal> readings) noexcept;

/// The error of two stations that agree: their mean. StationsDisagree when
/// they differ more than kStationAgreement.
[[nodiscard]] OffsetResult combineStations(
    core::Deviation<core::ppm> first,
    core::Deviation<core::ppm> second) noexcept;

/// The values that correct kDamping of the measured error; only the
/// frequency changes. The current values within kUnchangedBand.
/// OutOfLimits when the measure or the new frequency is not plausible.
[[nodiscard]] std::expected<PowerUpParams, XtalError> proposeCrystal(
    const PowerUpParams& current,
    core::Deviation<core::ppm> measured) noexcept;

}  // namespace radio
