// uses-cert: stamp-file GOLD 9225-C803-B67C-1E01
/// @file
/// Payload of the stored active state (record kind ActiveSound):
///
///   0   kind of the scene: 0 factory, 1 user
///   1   factory scene (place in the table below) or user slot 1..8
///   2   kind of the preset: 0 factory, 1 user
///   3   factory preset (place in the table below) or user slot 0..9
///   4   power of the optical output
///
/// Values only: no function lives here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "dsp/eq_preset.hpp"
#include "dsp/scene_id.hpp"

namespace dsp {

/// Stored kind of a name.
enum class StoredNameKind : std::uint8_t { Factory = 0, User = 1 };

/// Stored byte of each factory scene: its place here.
constexpr std::array<mixer::FactoryScene, 4> kStoredFactoryScenes{
    mixer::FactoryScene::Radio, mixer::FactoryScene::Bluetooth,
    mixer::FactoryScene::WebRadio, mixer::FactoryScene::RadioPlusPhone};

/// Stored byte of each factory preset: its place here.
constexpr std::array<FactoryPreset, 12> kStoredFactoryPresets{
    FactoryPreset::Neutral,   FactoryPreset::Music,
    FactoryPreset::Bass,      FactoryPreset::Classical,
    FactoryPreset::Voice,     FactoryPreset::Night,
    FactoryPreset::Rock,      FactoryPreset::Pop,
    FactoryPreset::Dance,     FactoryPreset::Live,
    FactoryPreset::LargeHall, FactoryPreset::Jazz};

/// Offsets inside the payload.
constexpr std::size_t kActiveSceneOffset = 0;
constexpr std::size_t kActivePresetOffset = 2;
constexpr std::size_t kActiveOpticalOffset = 4;

/// Offsets inside a name: its kind, then its value.
constexpr std::size_t kStoredNameKindOffset = 0;
constexpr std::size_t kStoredNameValueOffset = 1;

/// Bytes of the whole payload.
constexpr std::size_t kActivePayloadBytes = 5;

}  // namespace dsp
