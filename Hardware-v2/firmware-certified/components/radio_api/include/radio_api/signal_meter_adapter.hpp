// uses-cert: stamp-file GOLD B069-65A9-CB23-DE43
/// @file
/// The reception of the radio as the signal port of the HTTP layer.
#pragma once

#include <expected>

#include "api/signal_meter.hpp"
#include "radio/analog_state.hpp"
#include "radio/radio_health_source.hpp"

namespace radio_api {

/// Scores the last measure of the band the chip runs. It sends nothing to
/// the radio: the refresh of the radio task keeps the measure recent.
// uses-cert: stamp GOLD 9C38-7A31-2C29-3BCA
class SignalMeterAdapter final : public api::ISignalMeter {
public:
    /// @param health  Holds the last measures.
    /// @param analog  Tells whether the radio is powered.
    SignalMeterAdapter(const radio::IRadioHealthSource& health,
                       const radio::IAnalogState& analog) noexcept;

    /// The measure and its score; a failure when there is none.
    [[nodiscard]] std::expected<api::SignalQualityView, api::PortFailure>
    quality() const override;

private:
    const radio::IRadioHealthSource& health_;
    const radio::IAnalogState& analog_;
};

}  // namespace radio_api
