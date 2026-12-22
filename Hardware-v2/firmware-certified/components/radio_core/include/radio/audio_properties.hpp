// uses-cert: stamp-file GOLD 3723-1B29-0A3F-8AA4
/// @file
/// Properties of the audio output of the chip.
#pragma once

#include <expected>
#include <utility>

#include "radio/property_units.hpp"
#include "radio/property.hpp"
#include "core/quantity.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// A sample rate the audio bus runs at.
// uses-cert: stamp GOLD 47C8-2835-0B1D-38BA
class AudioSampleRate {
public:
    /// Accepts the rate of the DSP bus only; BadArgument otherwise.
    // uses-cert: stamp GOLD E26F-6D3B-0417-0AA7
    [[nodiscard]] static constexpr RadioResult<AudioSampleRate> make(
        Hertz rate) noexcept
    {
        if (rate.value() != kBusSampleRateHz) {
            return std::unexpected(RadioError::BadArgument);
        }
        return AudioSampleRate{rate};
    }

    /// The rate.
    // uses-cert: stamp GOLD 0FE0-7EED-E1EC-B9C0
    [[nodiscard]] constexpr Hertz hertz() const noexcept { return rate_; }

private:
    // uses-cert: stamp GOLD 19FB-C36F-4D86-892A
    constexpr explicit AudioSampleRate(Hertz rate) noexcept : rate_(rate) {}

    Hertz rate_;
};

/// A step of the chip attenuator. The volume is set on the DSP, so only
/// the two ends are needed.
// uses-cert: stamp GOLD 968B-22FD-4C82-DF33
class ChipVolume {
public:
    /// Loudest step.
    // uses-cert: stamp GOLD 9C8A-1B11-BA53-B50F
    [[nodiscard]] static constexpr ChipVolume maximum() noexcept
    {
        return ChipVolume{kChipVolumeMax};
    }

    /// Silent step.
    // uses-cert: stamp GOLD AD86-4C9B-8EDD-CDC8
    [[nodiscard]] static constexpr ChipVolume muted() noexcept
    {
        return ChipVolume{kChipVolumeMuted};
    }

    /// Step number.
    // uses-cert: stamp GOLD 090E-CEE7-B695-B772
    [[nodiscard]] constexpr std::uint16_t step() const noexcept
    {
        return step_;
    }

private:
    // uses-cert: stamp GOLD 76B7-A321-E79E-F3D5
    constexpr explicit ChipVolume(std::uint16_t step) noexcept : step_(step)
    {
    }

    std::uint16_t step_;
};

/// Makes the properties of the digital and audio output.
// uses-cert: stamp GOLD ADA5-0BF8-85BF-C4D7
class DigitalAudioProperties {
public:
    /// The chip is I2S slave: the DSP drives the clocks.
    // uses-cert: stamp GOLD 1B75-2BDB-DDAC-0C27
    [[nodiscard]] static constexpr Property slavePort() noexcept
    {
        return {PropertyId::DigitalOutputSelect, PropertyValue{0}};
    }

    /// Frame of the I2S port.
    // uses-cert: stamp GOLD 16D6-27DA-FEBB-C04A
    [[nodiscard]] static constexpr Property format(
        I2sFrameFormat frame) noexcept
    {
        return {PropertyId::DigitalOutputFormat,
                PropertyValue{std::to_underlying(frame)}};
    }

    /// Sample rate of the I2S port.
    // uses-cert: stamp GOLD 4219-7D1C-FE16-F401
    [[nodiscard]] static constexpr Property sampleRate(
        AudioSampleRate rate) noexcept
    {
        return {PropertyId::DigitalOutputSampleRate,
                PropertyValue{
                    static_cast<std::uint16_t>(rate.hertz().value())}};
    }

    /// Pins that are switched on.
    // uses-cert: stamp GOLD D4AE-3B34-38D1-CBE8
    [[nodiscard]] static constexpr Property outputEnable(
        DigitalOutput outputs) noexcept
    {
        return {PropertyId::PinConfigEnable,
                PropertyValue{std::to_underlying(outputs)}};
    }

    /// Mute of the output.
    // uses-cert: stamp GOLD 3FD4-152A-0C30-4DEF
    [[nodiscard]] static constexpr Property mute(AudioMute mute) noexcept
    {
        return {PropertyId::AudioMute,
                PropertyValue{std::to_underlying(mute)}};
    }

    /// Stereo or mono.
    // uses-cert: stamp GOLD A413-0B99-C145-1200
    [[nodiscard]] static constexpr Property channels(
        AudioChannels channels) noexcept
    {
        return {PropertyId::AudioOutputConfig,
                PropertyValue{std::to_underlying(channels)}};
    }

    /// Volume of the chip.
    // uses-cert: stamp GOLD 053B-DAE2-11EA-0A33
    [[nodiscard]] static constexpr Property volume(
        ChipVolume volume) noexcept
    {
        return {PropertyId::AudioVolume, PropertyValue{volume.step()}};
    }
};

}  // namespace radio
