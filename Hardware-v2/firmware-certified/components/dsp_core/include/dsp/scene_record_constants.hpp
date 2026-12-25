// uses-cert: stamp-file GOLD 884F-B057-D593-6C60
/// @file
/// Payload of a stored scene (record kind Scene, little endian):
///
///   0..5   level of the inputs radio, Bluetooth, ESP32 (int16, 0.1 dB)
///   6..7   speaker: routing, power (its level belongs to the volume)
///   8..11  ESP32 output: level (int16, 0.1 dB), routing, power
///   12..15 optical output: level (int16, 0.1 dB), routing, power
///
/// The power of the optical output is stored but ignored when the scene is
/// applied (dsp/scene_apply.hpp): the active state owns it. The byte is kept
/// for a future use.
///
/// Mutes are never stored. An empty payload is a cleared slot. Values only:
/// no function lives here.
#pragma once

#include <array>
#include <cstddef>

#include "dsp/mix_strips.hpp"
#include "dsp/mixer_types.hpp"

namespace dsp {

/// Inputs in the order they are stored.
constexpr std::array<MixerInput, kMixerStripCount> kStoredInputs{
    MixerInput::Radio, MixerInput::Bluetooth, MixerInput::Esp32};

/// Outputs whose level is stored, in order; the speaker comes before them.
constexpr std::array<MixerOutput, 2> kStoredLevelledOutputs{
    MixerOutput::Esp32, MixerOutput::Toslink};

/// Stored byte of each routing: its place here.
constexpr std::array<mixer::StereoRouting, 5> kStoredRoutings{
    mixer::StereoRouting::Stereo, mixer::StereoRouting::Mono,
    mixer::StereoRouting::Swapped, mixer::StereoRouting::LeftOnly,
    mixer::StereoRouting::RightOnly};

/// Stored byte of each power: its place here.
constexpr std::array<mixer::OutputPower, 2> kStoredPowers{
    mixer::OutputPower::Off, mixer::OutputPower::On};

/// Bytes of a level.
constexpr std::size_t kStoredLevelBytes = 2;

/// Bytes of a routing and a power.
constexpr std::size_t kStoredSwitchBytes = 2;

/// Offsets inside a routing and a power.
constexpr std::size_t kStoredRoutingOffset = 0;
constexpr std::size_t kStoredPowerOffset = 1;

/// Bytes of an output with its level.
constexpr std::size_t kStoredOutputBytes =
    kStoredLevelBytes + kStoredSwitchBytes;

/// Where the speaker starts.
constexpr std::size_t kSceneSpeakerOffset =
    kStoredInputs.size() * kStoredLevelBytes;

/// Where the outputs with a level start.
constexpr std::size_t kSceneOutputsOffset =
    kSceneSpeakerOffset + kStoredSwitchBytes;

/// Bytes of the whole payload.
constexpr std::size_t kScenePayloadBytes =
    kSceneOutputsOffset + kStoredLevelledOutputs.size() * kStoredOutputBytes;

}  // namespace dsp
