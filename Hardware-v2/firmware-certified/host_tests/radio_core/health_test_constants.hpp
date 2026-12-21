// uses-cert: stamp-file GOLD CE9B-3864-2602-2A5D
/// @file
/// Sample values of the radio health tests.
#pragma once

#include <array>
#include <string_view>
#include <utility>

#include "radio/radio_error.hpp"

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
    });

}  // namespace radio_test
