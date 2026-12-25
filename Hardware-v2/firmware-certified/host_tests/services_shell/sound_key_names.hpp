// uses-cert: stamp-file GOLD 8233-B95A-BD4A-9207
/// @file
/// The keys of the sound records, as NVS files them.
#pragma once

#include <array>
#include <string_view>
#include <utility>

#include "svc/key_value_store.hpp"

namespace services_shell_test {

/// The keys of the sound records and their NVS names.
inline constexpr std::array<std::pair<svc::StoreKey, std::string_view>, 22>
    kSoundKeyNames{{
        {svc::StoreKey::ActiveSound, "sound_now"},
        {svc::StoreKey::MixScene1, "mix_scene1"},
        {svc::StoreKey::MixScene2, "mix_scene2"},
        {svc::StoreKey::MixScene3, "mix_scene3"},
        {svc::StoreKey::MixScene4, "mix_scene4"},
        {svc::StoreKey::MixScene5, "mix_scene5"},
        {svc::StoreKey::MixScene6, "mix_scene6"},
        {svc::StoreKey::MixScene7, "mix_scene7"},
        {svc::StoreKey::MixScene8, "mix_scene8"},
        {svc::StoreKey::EqPreset0, "eq_preset0"},
        {svc::StoreKey::EqPreset1, "eq_preset1"},
        {svc::StoreKey::EqPreset2, "eq_preset2"},
        {svc::StoreKey::EqPreset3, "eq_preset3"},
        {svc::StoreKey::EqPreset4, "eq_preset4"},
        {svc::StoreKey::EqPreset5, "eq_preset5"},
        {svc::StoreKey::EqPreset6, "eq_preset6"},
        {svc::StoreKey::EqPreset7, "eq_preset7"},
        {svc::StoreKey::EqPreset8, "eq_preset8"},
        {svc::StoreKey::EqPreset9, "eq_preset9"},
        {svc::StoreKey::OutputSpeaker, "out_speaker"},
        {svc::StoreKey::OutputToslink, "out_toslink"},
        {svc::StoreKey::OutputEsp32, "out_esp32"}}};

}  // namespace services_shell_test
