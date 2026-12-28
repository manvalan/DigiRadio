// uses-cert: stamp-file GOLD 72FD-659A-D866-516C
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
/// app takes a declared group as complete. For the same reason the sleep
/// timer is "timer" and the alarms, not composed, are a group of their own.
/// "calibration" is here because all its routes are composed: the antenna
/// curve, the crystal job and xtal-calibrate (Architetto 28/12, F3).
constexpr auto kComposedRouteGroups = std::to_array<api::RouteGroup>({
    {api::Feature::Tuner, api::kTunerRoutes},
    {api::Feature::Calibration, api::kCalibrationRoutes},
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
    {api::Feature::Timer, api::kSleepRoutes},
    {api::Feature::Electrical, api::kElectricalRoutes},
    {api::Feature::Fs, api::kFsRoutes},
    {api::Feature::Mixer, api::kMixerRoutes},
    {api::Feature::MixerScenes, api::kSceneRoutes},
    {api::Feature::Eq, api::kEqualizerRoutes},
    {api::Feature::Outputs, api::kOutputRoutes},
});

}  // namespace composition
