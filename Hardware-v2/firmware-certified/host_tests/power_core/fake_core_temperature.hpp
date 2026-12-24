// uses-cert: stamp-file GOLD 115A-776D-24C5-2B35
/// @file
/// A die temperature that the test sets.
#pragma once

#include <optional>

#include "power/charge_temperature.hpp"

namespace power_test {

/// Gives the reading the test set; nothing until it sets one.
// uses-cert: stamp GOLD EECF-F837-49DE-EFDF
class FakeCoreTemperature final : public power::ICoreTemperature {
public:
    /// Sets what the next reads give.
    // uses-cert: stamp GOLD 5E72-91A3-60A6-D198
    void set(std::optional<power::DieTemperature> reading) noexcept
    {
        reading_ = reading;
    }

    /// The reading set last.
    // uses-cert: stamp GOLD 2D62-637E-3BB7-895E
    [[nodiscard]] std::optional<power::DieTemperature> read() override
    {
        return reading_;
    }

private:
    std::optional<power::DieTemperature> reading_{};
};

}  // namespace power_test
