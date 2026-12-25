// uses-cert: stamp-file GOLD 0F07-CDB3-5BB3-E8B0
/// @file
/// Keys and times of the stored sound. Values only: no function lives here.
#pragma once

#include <array>

#include "core/quantity.hpp"
#include "dsp/mix_scene_constants.hpp"
#include "dsp/preset_constants.hpp"
#include "svc/key_value_store.hpp"
#include "svc/profile_constants.hpp"

namespace dsp_ports {

/// The key of every scene slot, from the first.
constexpr std::array<svc::StoreKey, 8> kMixSceneKeys{
    svc::StoreKey::MixScene1, svc::StoreKey::MixScene2,
    svc::StoreKey::MixScene3, svc::StoreKey::MixScene4,
    svc::StoreKey::MixScene5, svc::StoreKey::MixScene6,
    svc::StoreKey::MixScene7, svc::StoreKey::MixScene8};

/// The key of every preset slot, from the first.
constexpr std::array<svc::StoreKey, dsp::kUserPresetCount> kEqPresetKeys{
    svc::StoreKey::EqPreset0, svc::StoreKey::EqPreset1,
    svc::StoreKey::EqPreset2, svc::StoreKey::EqPreset3,
    svc::StoreKey::EqPreset4, svc::StoreKey::EqPreset5,
    svc::StoreKey::EqPreset6, svc::StoreKey::EqPreset7,
    svc::StoreKey::EqPreset8, svc::StoreKey::EqPreset9};

static_assert(kMixSceneKeys.size() ==
                  dsp::mixer::UserSceneSlotRange::kMax -
                      dsp::mixer::UserSceneSlotRange::kMin + 1,
              "one key per scene slot");

/// The active state is written like the profiles: after the same quiet time,
/// and read again after the same wait.
/// In the order of dsp::MixerOutput.
constexpr std::array<svc::StoreKey, 3> kOutputKeys{
    svc::StoreKey::OutputSpeaker, svc::StoreKey::OutputToslink,
    svc::StoreKey::OutputEsp32};

constexpr core::Delay<core::ms> kActiveSoundWriteDelay =
    svc::kProfileWriteDelay;
constexpr core::Delay<core::ms> kActiveSoundReloadDelay =
    svc::kProfileReloadDelay;

}  // namespace dsp_ports
