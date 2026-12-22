// uses-cert: stamp-file GOLD D4A4-E781-46E0-568C
/// @file
/// Replies of DAB_GET_EVENT_STATUS, written by hand.
#pragma once

#include <array>
#include <cstdint>

namespace radio_test {

/// Lead-in, CTS, three status bytes and the flags.
constexpr std::array<std::uint8_t, 6> kEventLinking = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x04};
constexpr std::array<std::uint8_t, 6> kEventOeAndFreq = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x0A};
constexpr std::array<std::uint8_t, 6> kEventAllUnknown = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0xC0};

/// The flags of the first two together, and all four events.
constexpr std::uint8_t kBothEventBits = 0x0E;
constexpr std::uint8_t kLinkingBit = 0x04;

}  // namespace radio_test
