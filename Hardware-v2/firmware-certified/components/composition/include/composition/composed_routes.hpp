// uses-cert: stamp-file GOLD 50E1-5FB3-A812-B2AB
/// @file
/// The route groups this image composes, for the version route.
#pragma once

#include <array>

#include "api/route_features.hpp"

namespace composition {

/// Every route table with at least one route composed. A table that answers
/// 503 not_composed in all its routes is not here; the composition adds it
/// when it composes it. The system control table is here for the safe and
/// version routes: standby and battery are not composed yet.
constexpr auto kComposedRouteGroups = std::to_array<api::RouteGroup>({
    {api::Feature::Tuner, api::kTunerRoutes},
    {api::Feature::Audio, api::kAudioRoutes},
    {api::Feature::Diag, api::kDiagRoutes},
    {api::Feature::Analog, api::kAnalogRoutes},
    {api::Feature::Wifi, api::kWifiRoutes},
    {api::Feature::System, api::kSystemControlRoutes},
    {api::Feature::Page, api::kRootPageRoutes},
    {api::Feature::Update, api::kUpdatePageRoutes},
    {api::Feature::Wifi, api::kSetupPageRoutes},
    {api::Feature::Wifi, api::kWifiLongRoutes},
});

}  // namespace composition
