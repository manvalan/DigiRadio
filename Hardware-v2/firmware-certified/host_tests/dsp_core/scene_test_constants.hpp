// uses-cert: stamp-file GOLD 8E7B-79DD-AF0D-6973
/// @file
/// Levels, rooms and boosts of the scene transition tests, in tenths of a
/// dB.
#pragma once

#include "core/quantity.hpp"

namespace dsp::test {

constexpr core::Level<core::ddB> kSceneUnity{0};
constexpr core::Level<core::ddB> kSceneSoft{-200};
constexpr core::Level<core::ddB> kSceneSofter{-300};
constexpr core::Level<core::ddB> kSceneLoud{30};

constexpr core::Level<core::ddB> kSceneNoBoost{0};
constexpr core::Level<core::ddB> kSceneStrongBoost{90};

constexpr core::Level<core::ddB> kSceneNoRoom{0};
constexpr core::Level<core::ddB> kSceneOneInputRoom{-30};
constexpr core::Level<core::ddB> kSceneBoostRoom{-60};
constexpr core::Level<core::ddB> kSceneBothRoom{-90};

}  // namespace dsp::test
