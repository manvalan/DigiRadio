// uses-cert: stamp-file GOLD 79F0-EC20-3AA1-8108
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
// uses-cert: stamp GOLD 4E70-D99F-2FF6-5D5D
class AudioSampleRate {
public:
    /// Accepts the rate of the DSP bus only; BadArgument otherwise.
    // uses-cert: stamp GOLD 1661-2F03-9A90-B451
    [[nodiscard]] static constexpr RadioResult<AudioSampleRate> make(
        Hertz rate) noexcept
    {
        if (rate.value() != kBusSampleRateHz) {
            return std::unexpected(RadioError::BadArgument);
        }
        return AudioSampleRate{rate};
    }

    /// The rate.
    // uses-cert: stamp GOLD DCFF-727A-835C-11B5
    [[nodiscard]] constexpr Hertz hertz() const noexcept { return rate_; }

private:
    // uses-cert: stamp GOLD EF9F-D702-D580-C6CA
    constexpr explicit AudioSampleRate(Hertz rate) noexcept : rate_(rate) {}

    Hertz rate_;
};

/// A step of the chip attenuator. The volume is set on the DSP, so only
/// the two ends are needed.
// uses-cert: stamp GOLD 7958-2ABA-9653-3EC1
class ChipVolume {
public:
    /// Loudest step.
    // uses-cert: stamp GOLD FC62-42A8-6078-34E6
    [[nodiscard]] static constexpr ChipVolume maximum() noexcept
    {
        return ChipVolume{kChipVolumeMax};
    }

    /// Silent step.
    // uses-cert: stamp GOLD 9B8D-6002-97FF-F549
    [[nodiscard]] static constexpr ChipVolume muted() noexcept
    {
        return ChipVolume{kChipVolumeMuted};
    }

    /// Step number.
    // uses-cert: stamp GOLD 95ED-5270-AE87-7C28
    [[nodiscard]] constexpr std::uint16_t step() const noexcept
    {
        return step_;
    }

private:
    // uses-cert: stamp GOLD 985C-D0BC-9676-1868
    constexpr explicit ChipVolume(std::uint16_t step) noexcept : step_(step)
    {
    }

    std::uint16_t step_;
};

/// Makes the properties of the digital and audio output.
// uses-cert: stamp GOLD E8F7-847E-9302-8ACE
class DigitalAudioProperties {
public:
    /// The chip is I2S slave: the DSP drives the clocks.
    // uses-cert: stamp GOLD A2E8-F78F-1436-D322
    [[nodiscard]] static constexpr Property slavePort() noexcept
    {
        return {PropertyId::DigitalOutputSelect, PropertyValue{0}};
    }

    /// Frame of the I2S port.
    // uses-cert: stamp GOLD 684E-2BF9-4AB1-B8E4
    [[nodiscard]] static constexpr Property format(
        I2sFrameFormat frame) noexcept
    {
        return {PropertyId::DigitalOutputFormat,
                PropertyValue{std::to_underlying(frame)}};
    }

    /// Sample rate of the I2S port.
    // uses-cert: stamp GOLD FFB4-A6F9-73E3-5A92
    [[nodiscard]] static constexpr Property sampleRate(
        AudioSampleRate rate) noexcept
    {
        return {PropertyId::DigitalOutputSampleRate,
                PropertyValue{
                    static_cast<std::uint16_t>(rate.hertz().value())}};
    }

    /// Pins that are switched on.
    // uses-cert: stamp GOLD F4E8-1A76-2EE8-6EDD
    [[nodiscard]] static constexpr Property outputEnable(
        DigitalOutput outputs) noexcept
    {
        return {PropertyId::PinConfigEnable,
                PropertyValue{std::to_underlying(outputs)}};
    }

    /// Mute of the output.
    // uses-cert: stamp GOLD 505E-2E73-902D-39AB
    [[nodiscard]] static constexpr Property mute(AudioMute mute) noexcept
    {
        return {PropertyId::AudioMute,
                PropertyValue{std::to_underlying(mute)}};
    }

    /// Stereo or mono.
    // uses-cert: stamp GOLD F962-6943-AEAF-31F4
    [[nodiscard]] static constexpr Property channels(
        AudioChannels channels) noexcept
    {
        return {PropertyId::AudioOutputConfig,
                PropertyValue{std::to_underlying(channels)}};
    }

    /// Volume of the chip.
    // uses-cert: stamp GOLD 4B19-00A0-4F2B-1825
    [[nodiscard]] static constexpr Property volume(
        ChipVolume volume) noexcept
    {
        return {PropertyId::AudioVolume, PropertyValue{volume.step()}};
    }
};

}  // namespace radio
