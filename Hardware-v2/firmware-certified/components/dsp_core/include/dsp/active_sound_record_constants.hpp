// uses-cert: stamp-file GOLD C64D-5FB8-8F2A-8B4A
/// @file
/// Payload of the stored active state (record kind ActiveSound, version 2):
///
///   0     kind of the scene: 0 factory, 1 user, 2 custom
///   1     factory scene (place in the table below), user slot 1..8, or
///         zero for a custom one
///   2     kind of the curve: 0 factory preset, 1 user preset, 2 custom
///   3     factory preset (place in the table below), user slot 0..9, or
///         zero for a custom curve
///   4     power of the optical output
///   5..   only for a custom scene: the 16 bytes of the payload of a scene
///         record (dsp/scene_record_constants.hpp), its optical power off
///   then  only for a custom curve: the 70 bytes of the ten bands of a
///         preset record (dsp/preset_record_constants.hpp)
///
/// So it is 5, 21, 75 or 91 bytes long. Version 1 is the first five bytes
/// with no custom kind; it is still read.
///
/// Values only: no function lives here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "dsp/eq_preset.hpp"
#include "dsp/scene_id.hpp"

namespace dsp {

/// Stored kind of a scene or of a curve: the two names, or the thing
/// itself.
enum class StoredNameKind : std::uint8_t {
    Factory = 0,
    User = 1,
    Custom = 2,
};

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

/// Bytes of the names and of the power, ahead of the custom forms.
constexpr std::size_t kActiveHeadBytes = 5;

}  // namespace dsp
