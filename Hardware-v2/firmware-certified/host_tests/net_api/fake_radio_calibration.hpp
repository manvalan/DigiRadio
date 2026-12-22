// uses-cert: stamp-file GOLD 24C3-4C27-AE78-E730
/// @file
/// Fake of the calibration port.
#pragma once

#include <optional>
#include <vector>

#include "api/radio_calibration.hpp"

namespace api_test {

/// A calibration that records what it was asked.
// uses-cert: stamp GOLD 0663-E025-38E5-AA40
class FakeRadioCalibration final : public api::IRadioCalibration {
public:
    /// Failure the save answers, when set.
    std::optional<api::PortFailure> failure;
    /// Every antenna setting saved.
    std::vector<api::AntennaCalibration> saved;

    /// Records the setting.
    // uses-cert: stamp GOLD FCA0-EB3A-469B-811D
    [[nodiscard]] std::expected<void, api::PortFailure> saveAntennaCap(
        const api::AntennaCalibration& calibration) override
    {
        saved.push_back(calibration);
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }
};

}  // namespace api_test
