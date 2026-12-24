// uses-cert: stamp-file GOLD F6E3-F6E2-CC11-ECA8
/// @file
/// The sample bank of the sound preset tests.
#pragma once

#include "api/preset_types.hpp"
#include "preset_test_constants.hpp"

namespace api_test {

/// One factory preset, one user preset in slot 1, a default and a last.
// uses-cert: stamp GOLD 87A7-7163-A311-E1F6
inline api::PresetBankView sampleBank()
{
    const api::EnhanceLevel none = api::EnhanceLevel::fixed(0);
    api::PresetBankView bank;
    bank.factory.push_back({*api::SoundPresetId::make(0),
                            *api::PresetName::make("Flat"), {}, none, none});
    api::SoundPreset mine{*api::SoundPresetId::make(kMineId),
                          *api::PresetName::make("Mine"), {},
                          api::EnhanceLevel::fixed(kMineStereo),
                          api::EnhanceLevel::fixed(kMineBass)};
    mine.eq[0].gain = api::PresetGain::fixed(kMineFirstGain);
    mine.eq[1].gain = api::PresetGain::fixed(kMineSecondGain);
    bank.user[1] = mine;
    bank.defaults.radio = mine.id;
    bank.last = bank.factory.front().id;
    return bank;
}

}  // namespace api_test
