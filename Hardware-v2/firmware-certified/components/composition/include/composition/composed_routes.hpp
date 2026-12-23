// uses-cert: stamp-file GOLD C304-9E8B-0870-7F0A
/// @file
/// The route groups this image composes, for the version route.
#pragma once

#include <array>

#include "api/route_features.hpp"

namespace composition {

/// Every route table with at least one route composed. A table that answers
/// 503 not_composed in all its routes is not here; the composition adds it
/// when it composes it. The system control table is not here although its
/// battery, safe and version routes are composed: standby is not, and the
/// app takes a declared group as complete.
constexpr auto kComposedRouteGroups = std::to_array<api::RouteGroup>({
    {api::Feature::Tuner, api::kTunerRoutes},
    {api::Feature::Stations, api::kStationRoutes},
    {api::Feature::Audio, api::kAudioRoutes},
    {api::Feature::Diag, api::kDiagRoutes},
    {api::Feature::Analog, api::kAnalogRoutes},
    {api::Feature::Wifi, api::kWifiRoutes},
    {api::Feature::Page, api::kRootPageRoutes},
    {api::Feature::Update, api::kUpdatePageRoutes},
    {api::Feature::Wifi, api::kSetupPageRoutes},
    {api::Feature::Wifi, api::kWifiLongRoutes},
    {api::Feature::Speaker, api::kSpeakerRoutes},
    {api::Feature::Battery, api::kBatteryRoutes},
});

}  // namespace composition
