// uses-cert: stamp-file GOLD 5EA1-F966-2F5E-A5FC
/// @file
/// The sound wanted from the DSP program, and the changes one command makes
/// to it.
#pragma once

#include <array>
#include <optional>
#include <variant>

#include "dsp/cell_map_v5_constants.hpp"
#include "dsp/eq_constants.hpp"
#include "dsp/eq_settings.hpp"

namespace dsp {

/// What one EQ stage should be: no value is the filter the program ships
/// with; a band at 0 dB sounds like it and keeps its centre and q.
using EqStageSetting = std::optional<EqBandSetting>;

/// Everything wanted that differs, or may differ, from the program.
// uses-cert: stamp GOLD D5C4-27E9-ABEF-9823
struct SoundSettings {
    /// One setting per stage of the EQ block.
    std::array<EqStageSetting, kEqStageCount> eq{};
};

/// The bands of the app's audio profile: the stages from
/// kEqFirstProfileStage on.
// uses-cert: stamp GOLD 5A19-868E-FA7F-7580
struct ProfileBands {
    /// Settings, in stage order.
    std::array<EqStageSetting, kEqProfileStages> stages{};
};

/// The bands the profile does not show: the stages from kEqFirstFreeStage on.
// uses-cert: stamp GOLD D41F-942F-6DAC-E1C8
struct FreeBands {
    /// Settings, in stage order.
    std::array<EqStageSetting, kEqFreeStages> stages{};
};

/// Every band that may be changed, so that all are adopted or none.
// uses-cert: stamp GOLD 0F0F-610E-8A2B-918A
struct EqBands {
    /// The bands of the profile.
    ProfileBands profile{};
    /// The bands after them.
    FreeBands free{};
};

/// One group of settings changed together.
using FeatureChange = std::variant<ProfileBands, FreeBands, EqBands>;

}  // namespace dsp
