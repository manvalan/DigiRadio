// uses-cert: stamp-file GOLD 44DF-1CDE-10C7-66B3
/// @file
/// FM_ACF_STATUS replies of the tests and the values they carry, written
/// by hand from AN649 Rev. 2.0 pp. 33-35 as quoted by the research notes
/// (ricerca/fm-acf-ricerca.md, R-a): lead-in byte, STATUS0-3, then RESP4
/// (interrupts), RESP5 (CONV D6-D4 and STATE D2-D0: blend, high cut,
/// soft mute), RESP6 ATTN, RESP7 HIGHCUT in 100 Hz, RESP8 PILOT and
/// STBLEND, RESP9-10 reserved.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio_test {

/// FM_ACF_STATUS without ACFACK: the interrupts stay as they are.
constexpr std::array<std::uint8_t, 2> kAcfStatusBytes = {0x33, 0x00};

/// Lead-in, four status bytes and RESP4 to RESP10.
constexpr std::size_t kAcfReplyLength = 12;

/// Every function active and still moving: all interrupts, STATE bits
/// set, CONV bits clear, ATTN 8 dB, HIGHCUT 40 (4 kHz), pilot and 37 %.
constexpr std::array<std::uint8_t, kAcfReplyLength> kAcfActiveReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x07, 0x07, 0x08, 0x28, 0xA5, 0x00, 0x00};

/// Values carried by kAcfActiveReply.
constexpr std::int32_t kActiveAttenuationDb = 8;
constexpr std::int32_t kActiveHighCutHz = 4000;
constexpr std::int32_t kActiveSeparationPct = 37;

/// Every function idle and settled: CONV bits set, STATE bits clear, the
/// reserved bits of RESP6 set (ATTN 0), HIGHCUT 200 (20 kHz), pilot and
/// 100 %.
constexpr std::array<std::uint8_t, kAcfReplyLength> kAcfIdleReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x70, 0xE0, 0xC8, 0xE4, 0x00, 0x00};

/// Values carried by kAcfIdleReply.
constexpr std::int32_t kIdleHighCutHz = 20000;
constexpr std::int32_t kFullSeparationPct = 100;

/// One bit per function: BLEND_CONV (D6) and HIGHCUT_STATE (D1).
constexpr std::array<std::uint8_t, kAcfReplyLength> kAcfBlendSettledReply =
    {0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x42, 0x00, 0x64, 0x80, 0x00, 0x00};

/// The other bits: HIGHCUT_CONV (D5), SMUTE_CONV (D4), SMUTE_STATE (D0).
constexpr std::array<std::uint8_t, kAcfReplyLength> kAcfMuteActiveReply =
    {0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x31, 0x00, 0x64, 0x80, 0x00, 0x00};

/// HIGHCUT_CONV (D5) alone.
constexpr std::array<std::uint8_t, kAcfReplyLength> kAcfHighCutConvReply =
    {0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x64, 0x80, 0x00, 0x00};

/// SMUTE_CONV (D4) alone.
constexpr std::array<std::uint8_t, kAcfReplyLength> kAcfMuteConvReply =
    {0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x64, 0x80, 0x00, 0x00};

/// No pilot, though STBLEND says 100 %; ATTN 31 dB and HIGHCUT 10
/// (1 kHz), both at the edge of their range.
constexpr std::array<std::uint8_t, kAcfReplyLength> kAcfNoPilotReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x70, 0x1F, 0x0A, 0x64, 0x00, 0x00};

/// Values carried by kAcfNoPilotReply.
constexpr std::int32_t kEdgeAttenuationDb = 31;
constexpr std::int32_t kEdgeHighCutHz = 1000;

/// Pilot and 0 %: the lowest separation.
constexpr std::array<std::uint8_t, kAcfReplyLength> kAcfMonoPilotReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x70, 0x00, 0xC8, 0x80, 0x00, 0x00};

/// HIGHCUT one step under 10 and one over 200: outside the range.
constexpr std::array<std::uint8_t, kAcfReplyLength> kAcfCutTooLowReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x70, 0x00, 0x09, 0x80, 0x00, 0x00};
constexpr std::array<std::uint8_t, kAcfReplyLength> kAcfCutTooHighReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x70, 0x00, 0xC9, 0x80, 0x00, 0x00};

/// STBLEND 101 %, with the pilot: outside the range.
constexpr std::array<std::uint8_t, kAcfReplyLength> kAcfOverSeparationReply =
    {0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x70, 0x00, 0xC8, 0xE5, 0x00, 0x00};

/// A reply that ends at RESP7, before PILOT and STBLEND.
constexpr std::array<std::uint8_t, kAcfReplyLength - 3> kAcfShortReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x70, 0x00, 0xC8};

/// A full-length reply read before CTS rose.
constexpr std::array<std::uint8_t, kAcfReplyLength> kAcfBusyReply = {};

/// ERR_CMD with CTS.
constexpr std::array<std::uint8_t, kAcfReplyLength> kAcfRefusedReply = {
    0x00, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

/// Transfers of a refresh up to the FM_RSQ_STATUS reply: the command,
/// one CTS poll and the reply. The next one is the FM_ACF_STATUS command.
constexpr std::size_t kRsqRefreshTransfers = 3;

}  // namespace radio_test
