// uses-cert: stamp-file GOLD D459-0E72-23D9-E130
/// @file
/// Sizes of the shell of the services.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace svc_shell {

/// Longest value the services store: room for the twenty stations.
inline constexpr core::Size<core::bytes> kServicesBlobMaxBytes{1024};

/// Longest key NVS accepts, without the terminator.
inline constexpr std::size_t kMaxNvsKeyChars = 15;

/// NVS names of svc::StoreKey, in its order.
inline constexpr std::array<const char*, 27> kServicesNvsKeys{
    "stations",   "playback",   "alarms",     "profiles",   "sound_now",
    "mix_scene1", "mix_scene2", "mix_scene3", "mix_scene4", "mix_scene5",
    "mix_scene6", "mix_scene7", "mix_scene8", "eq_preset0", "eq_preset1",
    "eq_preset2", "eq_preset3", "eq_preset4", "eq_preset5", "eq_preset6",
    "eq_preset7", "eq_preset8", "eq_preset9", "out_speaker", "out_toslink",
    "out_esp32",  "alarm_journal"};

static_assert(
    std::ranges::all_of(kServicesNvsKeys, [](std::string_view key) {
        return key.size() <= kMaxNvsKeyChars;
    }),
    "every key must fit NVS");

/// Period of the single services cycle (stations, playback, selector,
/// clock, sleep timer, profiles). The composition's task uses this one
/// constant; slower jobs are throttled from it (composizione-servizi.md).
inline constexpr core::Delay<core::ms> kServicesPeriod{100};

/// Time between two attempts to load a station list not loaded yet.
inline constexpr core::Delay<core::ms> kStationsReloadPeriod{5000};

/// Name of the sleep part of the "services" health section and of its
/// fields; short, to stay in its share.
inline constexpr char kSleepPartName[] = "sleep";
inline constexpr char kSleepPhaseField[] = "now";
inline constexpr char kSleepLeftField[] = "left";
inline constexpr char kSleepFailuresField[] = "fail";

/// Most failures the sleep part shows; more are written as this.
inline constexpr std::size_t kSleepFailuresShown = 99;

}  // namespace svc_shell
