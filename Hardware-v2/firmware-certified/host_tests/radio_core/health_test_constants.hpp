// uses-cert: stamp-file GOLD D3CF-FAC0-5476-547B
/// @file
/// Sample values of the radio health tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include <string_view>
#include <utility>

#include "radio/radio_error.hpp"

#include "radio/dab_signal.hpp"
namespace radio_test {

/// Every error with the name the health card shows for it.
constexpr auto kErrorNames =
    std::to_array<std::pair<radio::RadioError, std::string_view>>({
        {radio::RadioError::Timeout, "timeout"},
        {radio::RadioError::ChipMute, "chip_mute"},
        {radio::RadioError::CommandRejected, "command_rejected"},
        {radio::RadioError::BadReply, "bad_reply"},
        {radio::RadioError::BadArgument, "bad_argument"},
        {radio::RadioError::NotReady, "not_ready"},
        {radio::RadioError::ImageMissing, "image_missing"},
        {radio::RadioError::ImageCorrupt, "image_corrupt"},
        {radio::RadioError::NotBooted, "not_booted"},
        {radio::RadioError::WrongBand, "wrong_band"},
        {radio::RadioError::Bus, "bus"},
        {radio::RadioError::Gpio, "gpio"},
        {radio::RadioError::AnalogOff, "analog_off"},
        {radio::RadioError::UnknownService, "unknown_service"},
        {radio::RadioError::Busy, "busy"},
    });

/// Boot time of the sample chip, in milliseconds.
constexpr core::Delay<core::ms> kSampleBootTime{260};

/// FM measure of the sample channel: a signal below 0 dBuV.
constexpr std::int8_t kSampleFmRssi = -3;
constexpr std::int8_t kSampleFmSnr = -12;
constexpr std::uint32_t kSampleFmKhz = 104500;

/// DAB measure of the sample ensemble.
constexpr std::int8_t kSampleDabRssi = 41;
constexpr core::Level<core::dB> kSampleDabSnr{-5};
constexpr core::Level<core::dB> kSampleDabCnr{14};
constexpr core::Ratio<core::percent> kSampleFicQuality{98};
constexpr std::uint16_t kSampleFicErrors = 700;

/// Index of channel 12C in the Band III plan.
constexpr radio::DabChannelIndex kSampleDabIndex{30};

/// An index past the last channel of the plan.
constexpr radio::DabChannelIndex kUnknownDabIndex{200};

}  // namespace radio_test
