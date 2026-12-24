// uses-cert: stamp-file GOLD B96A-BE81-A67C-EB22
/// @file
/// The routes of the legacy contract listed in section 1.2 of the plan of
/// the extended API, and the ones this release leaves out. Data only.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "boot/http_types.hpp"

namespace api_test {

using boot::HttpMethod;

/// Why a legacy route is not served.
enum class LeftOutReason {
    /// Planned for the release after this one.
    NextRelease,
    /// Removed by a rule of the plan, for good.
    AbsentByRule,
};

/// One route as a client asks it.
// uses-cert: stamp GOLD 7A85-ECB1-E56B-6807
struct LegacyRoute {
    /// Method of the request.
    HttpMethod method;
    /// Path of the request.
    std::string_view path;
};

/// One route left out, and why.
// uses-cert: stamp GOLD 20A1-BB74-CB49-05EF
struct LeftOutRoute {
    /// The route.
    LegacyRoute route;
    /// The reason.
    LeftOutReason reason;
};

/// Rows of section 1.2 of the plan.
constexpr std::size_t kLegacyRouteCount = 61;

/// Routes the boot server registers by itself.
constexpr std::size_t kBootServerRouteCount = 3;

/// Rows of section 1.2, in the order of the plan.
constexpr auto kLegacyRoutes = std::to_array<LegacyRoute>({
    {HttpMethod::Get, "/"},
    {HttpMethod::Post, "/api/wifi"},
    {HttpMethod::Post, "/api/wifi/scan"},
    {HttpMethod::Post, "/api/wifi/reset"},
    {HttpMethod::Post, "/api/system/safe"},
    {HttpMethod::Post, "/api/system/ota"},
    {HttpMethod::Get, "/api/system/power"},
    {HttpMethod::Post, "/api/system/power"},
    {HttpMethod::Get, "/api/system/confirm"},
    {HttpMethod::Post, "/api/system/confirm"},
    {HttpMethod::Get, "/api/alarms"},
    {HttpMethod::Put, "/api/alarms"},
    {HttpMethod::Get, "/api/system/sleep"},
    {HttpMethod::Post, "/api/system/sleep"},
    {HttpMethod::Post, "/api/tuner/scan"},
    {HttpMethod::Post, "/api/tuner/scan/full"},
    {HttpMethod::Get, "/api/tuner/af"},
    {HttpMethod::Post, "/api/tuner/af"},
    {HttpMethod::Get, "/api/tuner/signal"},
    {HttpMethod::Get, "/api/tuner/spectrum"},
    {HttpMethod::Post, "/api/tuner/spectrum"},
    {HttpMethod::Get, "/api/tuner/slide"},
    {HttpMethod::Post, "/api/tuner/calibrate-antenna"},
    {HttpMethod::Post, "/api/tuner/xtal-calibrate"},
    {HttpMethod::Post, "/api/audio/reset"},
    {HttpMethod::Post, "/api/audio/stereo-enhance"},
    {HttpMethod::Post, "/api/audio/bass-enhance"},
    {HttpMethod::Post, "/api/audio/beep"},
    {HttpMethod::Get, "/api/audio/levels"},
    {HttpMethod::Get, "/api/dsp/params"},
    {HttpMethod::Put, "/api/dsp/param"},
    {HttpMethod::Get, "/api/dsp/features"},
    {HttpMethod::Put, "/api/dsp/features"},
    {HttpMethod::Get, "/api/dsp/vu"},
    {HttpMethod::Get, "/api/audio/presets"},
    {HttpMethod::Post, "/api/audio/presets/apply"},
    {HttpMethod::Post, "/api/audio/presets/save"},
    {HttpMethod::Post, "/api/audio/presets/delete"},
    {HttpMethod::Post, "/api/audio/presets/defaults"},
    {HttpMethod::Post, "/api/dsp/program"},
    {HttpMethod::Delete, "/api/dsp/program"},
    {HttpMethod::Post, "/api/dsp/eeprom"},
    {HttpMethod::Get, "/api/bluetooth/status"},
    {HttpMethod::Post, "/api/bluetooth/enable"},
    {HttpMethod::Post, "/api/bluetooth/disable"},
    {HttpMethod::Post, "/api/bluetooth/pair"},
    {HttpMethod::Post, "/api/bluetooth/pair/stop"},
    {HttpMethod::Post, "/api/bluetooth/disconnect"},
    {HttpMethod::Get, "/api/bluetooth/paired"},
    {HttpMethod::Post, "/api/bluetooth/scan"},
    {HttpMethod::Post, "/api/bluetooth/connect"},
    {HttpMethod::Get, "/api/bluetooth/speaker"},
    {HttpMethod::Post, "/api/bluetooth/speaker"},
    {HttpMethod::Delete, "/api/bluetooth/speaker"},
    {HttpMethod::Post, "/api/bluetooth/reconnect"},
    {HttpMethod::Post, "/api/bluetooth/auto-reconnect"},
    {HttpMethod::Get, "/api/bluetooth/a2dp-codec"},
    {HttpMethod::Post, "/api/bluetooth/a2dp-codec"},
    {HttpMethod::Get, "/api/streaming"},
    {HttpMethod::Post, "/api/streaming"},
    {HttpMethod::Put, "/api/stream/phone"},
});

/// The rows nothing serves; each one answers 404. Confirm is difference
/// D1; the DSP program is step 9.X27; web radio and phone audio are steps
/// 9.X33 and 9.X34.
constexpr auto kLeftOutRoutes = std::to_array<LeftOutRoute>({
    {{HttpMethod::Get, "/api/system/confirm"}, LeftOutReason::AbsentByRule},
    {{HttpMethod::Post, "/api/system/confirm"}, LeftOutReason::AbsentByRule},
    {{HttpMethod::Post, "/api/dsp/program"}, LeftOutReason::NextRelease},
    {{HttpMethod::Delete, "/api/dsp/program"}, LeftOutReason::NextRelease},
    {{HttpMethod::Post, "/api/dsp/eeprom"}, LeftOutReason::NextRelease},
    {{HttpMethod::Get, "/api/streaming"}, LeftOutReason::NextRelease},
    {{HttpMethod::Post, "/api/streaming"}, LeftOutReason::NextRelease},
    {{HttpMethod::Put, "/api/stream/phone"}, LeftOutReason::NextRelease},
});

/// Routes the legacy firmware never had; only the v2 serves them.
constexpr auto kVersionTwoRoutes = std::to_array<LegacyRoute>({
    {HttpMethod::Get, "/api/system/version"},
    {HttpMethod::Get, "/update"},
    {HttpMethod::Get, "/setup"},
    {HttpMethod::Get, "/api/audio/mixer"},
    {HttpMethod::Put, "/api/audio/mixer"},
});

}  // namespace api_test
