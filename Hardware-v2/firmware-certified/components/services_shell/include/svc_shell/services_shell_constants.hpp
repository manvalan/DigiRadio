// uses-cert: stamp-file GOLD EBA1-7954-8BD0-9CCB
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
inline constexpr std::array<const char*, 4> kServicesNvsKeys{
    "stations", "playback", "alarms", "profiles"};

static_assert(
    std::ranges::all_of(kServicesNvsKeys, [](std::string_view key) {
        return key.size() <= kMaxNvsKeyChars;
    }),
    "every key must fit NVS");

/// Time between two attempts to load a station list not loaded yet.
inline constexpr core::Delay<core::ms> kStationsReloadPeriod{5000};

}  // namespace svc_shell
