// uses-cert: stamp-file GOLD 976F-F4D1-FCA7-6E55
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
// uses-cert: stamp GOLD F44E-B48E-0479-72F8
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
    // uses-cert: stamp GOLD 24B8-7473-D409-3102
    [[nodiscard]] std::expected<api::EspI2sView, api::PortFailure> setting()
        const override
    {
        return answerOf(readFailure, view);
    }

    /// Records the store.
    // uses-cert: stamp GOLD 678D-11AF-9414-4D08
    [[nodiscard]] std::expected<void, api::PortFailure> store(
        const platform::ExplicitCommand&, dsp::Esp32I2s value) override
    {
        stored.push_back(value);
        return outcomeOf(storeFailure);
    }
};

}  // namespace api_test
