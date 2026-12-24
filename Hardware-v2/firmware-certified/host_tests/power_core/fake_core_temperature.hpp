// uses-cert: stamp-file GOLD BC78-6F82-2EF0-99EF
/// @file
/// A die temperature that the test sets.
#pragma once

#include <optional>

#include "power/charge_temperature.hpp"

namespace power_test {

/// Gives the reading the test set; nothing until it sets one.
// uses-cert: stamp GOLD E50D-1C03-4BAA-009C
class FakeCoreTemperature final : public power::ICoreTemperature {
public:
    /// Sets what the next reads give.
    // uses-cert: stamp GOLD CD3E-E465-6C0A-7FE9
    void set(std::optional<power::DieTemperature> reading) noexcept
    {
        reading_ = reading;
    }

    /// The reading set last.
    // uses-cert: stamp GOLD A58F-C415-8F70-DA64
    [[nodiscard]] std::optional<power::DieTemperature> read() override
    {
        return reading_;
    }

private:
    std::optional<power::DieTemperature> reading_{};
};

}  // namespace power_test
