// uses-cert: stamp-file GOLD 6F47-D151-AAD1-80CA
/// @file
/// Values used by the tests of the stored sound records.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "dsp/mix_strips.hpp"
#include "dsp/record_constants.hpp"

namespace record_test {

/// A payload of a few different bytes.
inline constexpr std::array<std::uint8_t, 4> kPayload{9, 8, 7, 6};

/// A byte that is the kind of no record.
inline constexpr std::uint8_t kUnknownKind = 'Z';

/// The version after the one written now.
inline constexpr std::uint8_t kNewerVersion = dsp::kRecordVersion + 1;

/// A version nothing ever wrote.
inline constexpr std::uint8_t kVersionZero = 0;

/// Bits flipped to damage a byte.
inline constexpr std::uint8_t kFlipMask = 0x5A;

/// Gains of the test scene, all different and none at unity.
inline constexpr auto kRadioGain = dsp::mixer::ChannelGain::fixed(
    core::Level<core::ddB>{-35});
inline constexpr auto kBluetoothGain = dsp::mixer::ChannelGain::fixed(
    core::Level<core::ddB>{-800});
inline constexpr auto kEsp32InGain = dsp::mixer::ChannelGain::fixed(
    core::Level<core::ddB>{120});
inline constexpr auto kSpeakerGain = dsp::mixer::ChannelGain::fixed(
    core::Level<core::ddB>{-60});
inline constexpr auto kEsp32OutGain = dsp::mixer::ChannelGain::fixed(
    core::Level<core::ddB>{-256});
inline constexpr auto kToslinkGain = dsp::mixer::ChannelGain::fixed(
    core::Level<core::ddB>{33});

/// The record of the test scene, without its CRC-32: kind, version, the
/// inputs radio, Bluetooth and ESP32, the speaker's routing and power,
/// then level, routing and power of the ESP32 and optical outputs.
inline constexpr std::array<std::uint8_t, 18> kSceneBody{
    'S',  1,    0xDD, 0xFF, 0xE0, 0xFC, 0x78, 0x00, 0x01,
    0x01, 0x00, 0xFF, 0x02, 0x01, 0x21, 0x00, 0x04, 0x01};

/// Offsets of fields in a scene record.
inline constexpr std::size_t kRadioLevelAt = 2;
inline constexpr std::size_t kSpeakerRoutingAt = 8;
inline constexpr std::size_t kSpeakerPowerAt = 9;
inline constexpr std::size_t kEsp32LevelAt = 10;
inline constexpr std::size_t kEsp32PowerAt = 13;
inline constexpr std::size_t kToslinkRoutingAt = 16;
inline constexpr std::size_t kToslinkPowerAt = 17;

/// A high byte that throws a level far out of its range.
inline constexpr std::uint8_t kFarHighByte = 0x40;

/// One past the last stored routing and power.
inline constexpr std::uint8_t kUnknownRouting = 5;
inline constexpr std::uint8_t kUnknownPower = 2;

}  // namespace record_test
