// uses-cert: stamp-file GOLD 15D1-9665-E63F-58DD
/// @file
/// A fake of the access to the ESP32 I2S option.
#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "api/esp_i2s_setting.hpp"
#include "fake_answer.hpp"
#include "fake_outcome.hpp"

namespace api_test {

/// Answers the view the test set and records every store.
// uses-cert: stamp GOLD B43A-4CCE-F51F-38C5
class FakeEspI2sSetting final : public api::IEspI2sSetting {
public:
    /// Failure the query answers, when set.
    std::optional<api::PortFailure> readFailure;
    /// Failure the store answers, when set.
    std::optional<api::PortFailure> storeFailure;
    /// Option in use and stored.
    api::EspI2sView view{{dsp::Esp32I2s::Off, dsp::OptionOrigin::Absent},
                         std::nullopt};
    /// Values stored.
    std::vector<dsp::Esp32I2s> stored;

    /// The set view.
    // uses-cert: stamp GOLD A892-AE73-1753-CD7B
    [[nodiscard]] std::expected<api::EspI2sView, api::PortFailure> setting()
        const override
    {
        return answerOf(readFailure, view);
    }

    /// Records the store.
    // uses-cert: stamp GOLD 9787-C915-224C-C2C7
    [[nodiscard]] std::expected<void, api::PortFailure> store(
        const platform::ExplicitCommand&, dsp::Esp32I2s value) override
    {
        stored.push_back(value);
        return outcomeOf(storeFailure);
    }
};

}  // namespace api_test
