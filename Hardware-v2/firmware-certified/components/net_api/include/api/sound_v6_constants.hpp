// uses-cert: stamp-file GOLD C099-2452-7A6A-335E
/// @file
/// Sizes of the bodies of the v6 sound routes. Values only: no function
/// lives here.
#pragma once

#include <cstddef>

#include "dsp/mix_scene_constants.hpp"

namespace api {

/// Slots of the scenes of the user.
constexpr std::size_t kUserSceneCount =
    dsp::mixer::UserSceneSlotRange::kMax -
    dsp::mixer::UserSceneSlotRange::kMin + 1;

/// Largest size of a band centre, in Hz, that is converted: beyond every
/// centre, and held by a frequency. A larger one is read as this.
constexpr double kReadBoundHz = 1000000;

}  // namespace api
