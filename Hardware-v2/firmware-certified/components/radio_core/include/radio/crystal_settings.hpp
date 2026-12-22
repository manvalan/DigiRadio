// uses-cert: stamp-file GOLD 51BB-68EB-6AE8-584B
/// @file
/// The crystal values in use, shared between the radio task and the readers.
#pragma once

#include <mutex>

#include "radio/crystal_resolver.hpp"
#include "radio/crystal_types.hpp"
#include "radio/power_up_source.hpp"

namespace radio {

/// Safe for any task. Only the radio task changes it.
// uses-cert: stamp GOLD 4734-F75B-F140-33F5
class CrystalSettings final : public IPowerUpSource {
public:
    /// Starts from the resolved values.
    explicit CrystalSettings(const ResolvedCrystal& resolved) noexcept;

    /// The values of the next boot.
    [[nodiscard]] PowerUpParams powerUp() const noexcept override;

    /// The values with their origin and the records.
    [[nodiscard]] ResolvedCrystal current() const noexcept;

    /// Boots with these values from now on, keeping the origin: a trial.
    void tryOut(const PowerUpParams& params) noexcept;

    /// The values are the calibration now, stored in NVS.
    void adopt(const PowerUpParams& params) noexcept;

    /// Goes back to what was in use before a trial.
    void restore(const ResolvedCrystal& previous) noexcept;

private:
    ResolvedCrystal current_;
    mutable std::mutex mutex_;
};

}  // namespace radio
