// uses-cert: stamp-file GOLD C0DE-4FE2-680F-1B24
/// @file
/// The reception of the radio as the signal port of the HTTP layer.
#pragma once

#include <expected>

#include "api/signal_meter.hpp"
#include "radio/analog_state.hpp"
#include "radio/radio_health_source.hpp"
#include "radio/tune_stamp.hpp"

namespace radio_api {

/// Scores the last measure of the band the chip runs, with the capacitor
/// and the age of the last tune. It sends nothing to the radio: the
/// refresh of the radio task keeps the measure recent.
// uses-cert: stamp GOLD D2D1-1941-D9BC-76A1
class SignalMeterAdapter final : public api::ISignalMeter {
public:
    /// @param health  Holds the last measures.
    /// @param analog  Tells whether the radio is powered.
    /// @param tunes   Holds the last tune.
    SignalMeterAdapter(const radio::IRadioHealthSource& health,
                       const radio::IAnalogState& analog,
                       const radio::ITuneSource& tunes) noexcept;

    /// The measure and its score; a failure when there is none.
    [[nodiscard]] std::expected<api::SignalQualityView, api::PortFailure>
    quality() const override;

private:
    /// The measure of the band the chip runs and its score.
    [[nodiscard]] std::expected<api::SignalQualityView, api::PortFailure>
    measured() const;

    const radio::IRadioHealthSource& health_;
    const radio::IAnalogState& analog_;
    const radio::ITuneSource& tunes_;
};

}  // namespace radio_api
