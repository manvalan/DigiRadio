// uses-cert: stamp-file GOLD 1301-B4D6-C0EE-864A
/// @file
/// Tries new values, stores them or goes back.
#pragma once

#include <expected>

#include "radio/band.hpp"
#include "radio/calibration_command.hpp"
#include "radio/calibration_outcome.hpp"
#include "radio/crystal_settings.hpp"
#include "radio/radio_desk.hpp"
#include "radio/xtal_stores.hpp"

namespace radio {

/// Reboots the chip with the values and keeps them only when it boots.
// uses-cert: stamp GOLD E6B3-9496-F28B-4386
class CrystalApply {
public:
    /// All must outlive the application.
    CrystalApply(RadioDesk& desk,
                 CrystalSettings& settings,
                 IXtalStore& store) noexcept;

    /// The report. BootFailed when the chip does not boot with the values:
    /// those in use before come back and nothing is stored.
    [[nodiscard]] std::expected<ApplyReport, XtalError> run(
        const command::ApplyCrystal& request);

private:
    /// Boots the band of before with the values; goes back to the previous
    /// ones when it fails.
    [[nodiscard]] std::expected<void, XtalError> tryBoot(
        const PowerUpParams& next, const Listening& before);

    /// Stores the values that booted and makes them the calibration.
    [[nodiscard]] PersistOutcome keep(const PowerUpParams& next);

    RadioDesk& desk_;
    CrystalSettings& settings_;
    IXtalStore& store_;
};

}  // namespace radio
