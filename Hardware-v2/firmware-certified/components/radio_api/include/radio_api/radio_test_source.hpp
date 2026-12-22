// uses-cert: stamp-file GOLD 545C-0033-FFE1-D613
/// @file
/// The test tone of the tuner, asked by the audio test. Owned by the radio:
/// its task implements it.
#pragma once

#include <cstdint>
#include <expected>

#include "core/bounded.hpp"
#include "core/quantity.hpp"
#include "radio_api/radio_test_constants.hpp"

namespace radio_api {

/// Frequency of the tone.
using ToneFrequency =
    core::Bounded<core::Frequency<core::Hz>, ToneFrequencyRange>;

/// Amplitude of the tone.
using ToneAmplitude = core::Bounded<std::uint8_t, ToneAmplitudeRange>;

/// The tone heard or silenced while it runs.
enum class ToneMute : std::uint8_t { Passing, Muted };

/// Why the tuner did not do what was asked.
enum class ToneSourceError : std::uint8_t { NotReady, Failed, Timeout };

/// Test source of the tuner. Calls block for a bounded time and may come
/// from any task but the radio task.
// uses-cert: stamp GOLD 7669-64A6-6383-642D
class IRadioTestSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IRadioTestSource() = default;

    /// Starts the tone. The radio also stops it by itself after an error,
    /// a deadline, or a change of band or station.
    [[nodiscard]] virtual std::expected<void, ToneSourceError> start(
        ToneFrequency frequency, ToneAmplitude amplitude) = 0;

    /// Silences or lets through the running tone.
    [[nodiscard]] virtual std::expected<void, ToneSourceError> mute(
        ToneMute state) = 0;

    /// Ends the tone and puts the sound back; harmless when none runs.
    virtual void stop() = 0;
};

}  // namespace radio_api
