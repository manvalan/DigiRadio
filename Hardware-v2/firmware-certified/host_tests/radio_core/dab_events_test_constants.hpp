// uses-cert: stamp-file GOLD 9866-DFE3-323F-4B51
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

/// A new service list, and no event at all.
constexpr std::array<std::uint8_t, 6> kEventServiceList = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x01};
constexpr std::array<std::uint8_t, 6> kEventNone = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00};

/// The flags of the first two together, and all four events.
constexpr std::uint8_t kBothEventBits = 0x0E;
constexpr std::uint8_t kLinkingBit = 0x04;

}  // namespace radio_test
