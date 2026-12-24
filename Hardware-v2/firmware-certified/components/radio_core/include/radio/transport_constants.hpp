// uses-cert: stamp-file GOLD EA57-1D7F-39D0-81F6
/// @file
/// Times of the Si4684 transport. Nothing else in the transport holds a
/// number.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/pin_level.hpp"
#include "core/quantity.hpp"
#include "radio/radio_constants.hpp"

namespace radio {

/// Longest wait for CTS after an ordinary command.
constexpr core::Delay<core::ms> kCtsTimeout{500};

/// Longest time the whole boot of the chip may take.
constexpr core::Delay<core::ms> kBootTimeout{3000};

/// Pause between two CTS polls.
constexpr core::Delay<core::ms> kCtsPollPeriod{2};

/// Level of the INTB line when the chip asks for attention.
constexpr core::PinLevel kIntbActiveLevel = core::PinLevel::Low;

/// Reads of all ones in a row after which the chip counts as mute.
constexpr std::size_t kMuteReadsLimit = 3;

/// Bytes read to see the status: the lead-in and STATUS0 to STATUS3.
constexpr std::size_t kCtsReplyBytes = kReplyLeadInBytes + kStatusBytes;

}  // namespace radio
