// uses-cert: stamp-file GOLD D71B-03B1-659D-B1AC
/// @file
/// Values used by the tests of the stored sound records.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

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
inline constexpr std::uint8_t kFarHighByte = 0x7F;

/// One past the last stored routing and power.
inline constexpr std::uint8_t kUnknownRouting = 5;
inline constexpr std::uint8_t kUnknownPower = 2;

/// A name and the longest one.
inline constexpr std::string_view kShortName = "Sera";
inline constexpr std::string_view kLongName = "abcdefghijklmnopqrstuvwx";

/// The stage of the test preset that differs from a factory curve.
inline constexpr std::uint8_t kChangedStage = 3;

/// The band put there: its frequency, quality in hundredths and gain.
inline constexpr core::Frequency<core::Hz> kBandHertz{1234};
inline constexpr core::Ratio<core::percent> kBandQuality{707};
inline constexpr core::Level<core::ddB> kBandGain{-45};

/// The first bytes of the preset record with the short name.
inline constexpr std::array<std::uint8_t, 8> kPresetHead{
    'P', 1, 4, 'S', 'e', 'r', 'a', 0};

/// The changed band as stored: notch, 1234 Hz, 7.07, -4.5 dB.
inline constexpr std::array<std::uint8_t, 7> kStoredBand{
    5, 0xD2, 0x04, 0xC3, 0x02, 0xD3, 0xFF};

/// Offsets of fields in a preset record.
inline constexpr std::size_t kNameLengthAt = 2;
inline constexpr std::size_t kPaddingAt = 20;
inline constexpr std::size_t kBandsAt = 27;
inline constexpr std::size_t kBandBytes = 7;
inline constexpr std::size_t kBandTypeAt = 0;
inline constexpr std::size_t kBandFrequencyHighAt = 2;
inline constexpr std::size_t kBandQualityHighAt = 4;
inline constexpr std::size_t kBandGainHighAt = 6;

/// Length of a whole preset record.
inline constexpr std::size_t kPresetRecordBytes = 101;

/// Name lengths no preset has.
inline constexpr std::uint8_t kNoName = 0;
inline constexpr std::uint8_t kTooLongNameLength = 25;

/// One past the last stored band type.
inline constexpr std::uint8_t kUnknownBandType = 6;

/// The active record of user scene 8, factory preset Jazz, optical on,
/// without its CRC-32.
inline constexpr std::array<std::uint8_t, 7> kActiveBody{'A', 2,  1, 8,
                                                         0,   11, 1};

/// The version of the active records that had no custom form, and the one
/// after the version written now.
inline constexpr std::uint8_t kOldActiveVersion = 1;
inline constexpr std::uint8_t kNewerActiveVersion =
    dsp::kActiveRecordVersion + 1;

/// Where the custom scene, or the custom curve when the scene is named,
/// starts in an active record.
inline constexpr std::size_t kCustomAt = 7;

/// The last slots of the user.
inline constexpr std::uint8_t kLastSceneSlot = 8;
inline constexpr std::uint8_t kLastPresetSlot = 9;

/// Offsets of fields in an active record.
inline constexpr std::size_t kSceneKindAt = 2;
inline constexpr std::size_t kSceneValueAt = 3;
inline constexpr std::size_t kPresetKindAt = 4;
inline constexpr std::size_t kPresetValueAt = 5;
inline constexpr std::size_t kOpticalAt = 6;

/// Stored kinds of a name, and one past them.
inline constexpr std::uint8_t kFactoryName = 0;
inline constexpr std::uint8_t kUserName = 1;
inline constexpr std::uint8_t kCustomName = 2;
inline constexpr std::uint8_t kUnknownName = 3;

/// One past the factory scenes and presets, and past the user slots.
inline constexpr std::uint8_t kUnknownFactoryScene = 4;
inline constexpr std::uint8_t kUnknownFactoryPreset = 12;
inline constexpr std::uint8_t kSceneSlotBelow = 0;
inline constexpr std::uint8_t kSceneSlotAbove = 9;
inline constexpr std::uint8_t kPresetSlotAbove = 10;

}  // namespace record_test
