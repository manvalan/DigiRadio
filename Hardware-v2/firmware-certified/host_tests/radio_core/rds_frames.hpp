// uses-cert: stamp-file GOLD 5BFB-C4DA-9E07-F709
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
// uses-cert: stamp GOLD 88B7-1F2E-CC3B-A733
struct RdsFrame {
    /// Blocks A to D.
    std::array<std::uint16_t, kBlocks> blocks{};
    /// BLEA to BLED, two bits each.
    std::uint8_t errors = 0;
};

/// The group bytes as RESP11 to RESP19 carry them.
// uses-cert: stamp GOLD D0DF-3C01-C4F2-6485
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
// uses-cert: stamp GOLD 167A-934B-CBAC-B95F
[[nodiscard]] inline radio::RdsGroup groupOf(const RdsFrame& frame) noexcept
{
    const auto raw = rawOf(frame);
    return radio::RdsGroup(std::span<const std::byte, radio::kRdsGroupBytes>(
        raw));
}

/// A whole SPI reply with this many groups left in the FIFO.
// uses-cert: stamp GOLD 5E62-1F12-8299-A528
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
