// uses-cert: stamp-file GOLD 18E8-27A3-81AD-908F
/// @file
/// RDS groups and FM_RDS_STATUS replies made for the tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/rds_group.hpp"
#include "rds_test_constants.hpp"

namespace radio_test {

/// The four blocks of a group and its error byte.
// uses-cert: stamp GOLD A81A-11FE-BFE7-A60C
struct RdsFrame {
    /// Blocks A to D.
    std::array<std::uint16_t, kBlocks> blocks{};
    /// BLEA to BLED, two bits each.
    std::uint8_t errors = 0;
};

/// The group bytes as RESP11 to RESP19 carry them.
// uses-cert: stamp GOLD A866-FCC1-C481-8D05
[[nodiscard]] inline std::array<std::byte, radio::kRdsGroupBytes> rawOf(
    const RdsFrame& frame) noexcept
{
    std::array<std::byte, radio::kRdsGroupBytes> raw{};
    raw[0] = static_cast<std::byte>(frame.errors);
    std::size_t at = 1;
    for (const std::uint16_t block : frame.blocks) {
        raw[at] = static_cast<std::byte>(block);
        raw[at + 1] = static_cast<std::byte>(block >> kRdsByteWidth);
        at += 2;
    }
    return raw;
}

/// The frame as a group.
// uses-cert: stamp GOLD 967C-3BC5-369D-A861
[[nodiscard]] inline radio::RdsGroup groupOf(const RdsFrame& frame) noexcept
{
    const auto raw = rawOf(frame);
    return radio::RdsGroup(std::span<const std::byte, radio::kRdsGroupBytes>(
        raw));
}

/// A whole SPI reply with this many groups left in the FIFO.
// uses-cert: stamp GOLD 518C-58F7-8A1A-4AC7
[[nodiscard]] inline std::array<std::uint8_t, kRdsReplyLength> rdsReply(
    const RdsFrame& frame, std::uint8_t used, std::uint8_t flags) noexcept
{
    std::array<std::uint8_t, kRdsReplyLength> reply{};
    reply[1] = kReplyCts;
    reply[kRdsFlagsOffset] = flags;
    reply[kRdsUsedOffset] = used;
    std::size_t at = kRdsGroupOffset;
    for (const std::byte each : rawOf(frame)) {
        reply[at++] = std::to_integer<std::uint8_t>(each);
    }
    return reply;
}

}  // namespace radio_test
