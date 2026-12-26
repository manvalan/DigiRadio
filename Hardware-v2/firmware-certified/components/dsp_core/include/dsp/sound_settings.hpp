// uses-cert: stamp-file GOLD 9B95-8F04-0AFD-B0F2
/// @file
/// The sound wanted from the DSP program, and the changes one command makes
/// to it.
#pragma once

#include <array>
#include <optional>
#include <variant>

#include "dsp/cell_map_v6_constants.hpp"
#include "dsp/eq_constants.hpp"
#include "dsp/eq_settings.hpp"

namespace dsp {

/// What one EQ stage should be: no value is the filter the program ships
/// with; a band at 0 dB sounds like it and keeps its centre and q.
using EqStageSetting = std::optional<EqBandSetting>;

/// Everything wanted that differs, or may differ, from the program.
// uses-cert: stamp GOLD 3579-9FCA-5FF8-1F9E
struct SoundSettings {
    /// One setting per stage of the EQ block.
    std::array<EqStageSetting, v6::kEqStageCount> eq{};
};

/// The bands of the app's audio profile: the stages from
/// kEqFirstProfileStage on.
// uses-cert: stamp GOLD CAC3-F7E2-1718-7E87
struct ProfileBands {
    /// Settings, in stage order.
    std::array<EqStageSetting, kEqProfileStages> stages{};
};

/// The bands the profile does not show: the stages from kEqFirstFreeStage on.
// uses-cert: stamp GOLD CF42-DA47-6C2C-1F57
struct FreeBands {
    /// Settings, in stage order.
    std::array<EqStageSetting, kEqFreeStages> stages{};
};

/// Every band that may be changed, so that all are adopted or none.
// uses-cert: stamp GOLD 3D85-5E23-BEB5-10CF
struct EqBands {
    /// The bands of the profile.
    ProfileBands profile{};
    /// The bands after them.
    FreeBands free{};
};

/// One group of settings changed together.
using FeatureChange = std::variant<ProfileBands, FreeBands, EqBands>;

}  // namespace dsp
