// uses-cert: stamp-file GOLD FAC1-70DC-CBF9-4DEA
/// @file
/// The refusals of the v6 sound routes and the names the app reads.
#pragma once

#include <array>
#include <string_view>
#include <utility>

#include "api/sound_refusals.hpp"

namespace api_test {

using NamedRefusal = std::pair<api::SoundRefusal, std::string_view>;

constexpr std::array<NamedRefusal, 16> kNamedRefusals{{
    {api::SoundRefusal::FixedLevel, "fixed_level"},
    {api::SoundRefusal::NoMute, "no_mute"},
    {api::SoundRefusal::OutOfRange, "out_of_range"},
    {api::SoundRefusal::AnalogOff, "analog_off"},
    {api::SoundRefusal::Busy, "busy"},
    {api::SoundRefusal::AlwaysOn, "always_on"},
    {api::SoundRefusal::AboveCeiling, "above_ceiling"},
    {api::SoundRefusal::UnpairedLevels, "unpaired_levels"},
    {api::SoundRefusal::UnknownScene, "unknown_scene"},
    {api::SoundRefusal::UnknownPreset, "unknown_preset"},
    {api::SoundRefusal::ReadOnly, "read_only"},
    {api::SoundRefusal::BadName, "bad_name"},
    {api::SoundRefusal::UnstableFilter, "unstable_filter"},
    {api::SoundRefusal::TooManyStages, "too_many_stages"},
    {api::SoundRefusal::WriteFailed, "dsp_failed"},
    {api::SoundRefusal::StoreFailed, "store_failed"},
}};

}  // namespace api_test
