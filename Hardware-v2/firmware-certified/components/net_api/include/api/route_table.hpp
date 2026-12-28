// uses-cert: stamp-file GOLD 58D7-1835-2B30-25E5
/// @file
/// The routes of the application API: path, method and the command each one
/// needs. The static checks keep a GET from ever changing state.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <string_view>

#include "api/api_constants.hpp"
#include "api/route_paths.hpp"
#include "boot/http_types.hpp"
#include "commands/command_rules.hpp"
#include "core/quantity.hpp"

namespace api {

/// One route of the application API.
// uses-cert: stamp GOLD 26BC-589D-720D-D984
struct ApiRoute {
    /// Path served; a string with static storage.
    const char* path;
    /// Method served.
    boot::HttpMethod method;
    /// Command the endpoint of the route asks the registry about.
    commands::CommandId command;
    /// Longest request body the route accepts; a longer one is 413.
    core::Size<core::bytes> maxBody = kDefaultBodyBytes;
};

/// The rows of the tables, one table after the other.
template <typename Row, std::size_t... Sizes>
// uses-cert: stamp GOLD B2F6-72CF-EB36-A9E2
constexpr std::array<Row, (Sizes + ...)> joinRows(
    const std::array<Row, Sizes>&... tables)
{
    std::array<Row, (Sizes + ...)> all{};
    auto next = all.begin();
    ((next = std::ranges::copy(tables, next).out), ...);
    return all;
}

/// The routes of the tuner.
constexpr std::array<ApiRoute, kTunerRouteCount> kTunerRoutes{{
    {kTunerStatusPath, boot::HttpMethod::Get,
     commands::CommandId::RadioRead, kMaxBodyBytes},
    {kTunerServicesPath, boot::HttpMethod::Get,
     commands::CommandId::RadioRead, kMaxBodyBytes},
    {kTunerTunePath, boot::HttpMethod::Post,
     commands::CommandId::RadioControl, kMaxBodyBytes},
    {kTunerPlayPath, boot::HttpMethod::Post,
     commands::CommandId::RadioControl, kMaxBodyBytes},
}};

/// The routes of the audio profile.
constexpr std::array<ApiRoute, kAudioRouteCount> kAudioRoutes{{
    {kAudioProfilePath, boot::HttpMethod::Get,
     commands::CommandId::AudioRead, kProfileBodyBytes},
    {kAudioProfilePath, boot::HttpMethod::Put,
     commands::CommandId::AudioWrite, kProfileBodyBytes},
}};

/// The routes of the saved stations.
constexpr std::array<ApiRoute, kStationRouteCount> kStationRoutes{{
    {kStationsPath, boot::HttpMethod::Get,
     commands::CommandId::StationsRead, kMaxBodyBytes},
    {kStationsPath, boot::HttpMethod::Post,
     commands::CommandId::StationsWrite, kMaxBodyBytes},
    {kStationsRemovePath, boot::HttpMethod::Post,
     commands::CommandId::StationsWrite, kMaxBodyBytes},
    {kStationsReorderPath, boot::HttpMethod::Post,
     commands::CommandId::StationsWrite, kMaxBodyBytes},
    {kStationsResetPath, boot::HttpMethod::Post,
     commands::CommandId::StationsWrite, kMaxBodyBytes},
    {kStationsTunePath, boot::HttpMethod::Post,
     commands::CommandId::RadioControl, kMaxBodyBytes},
}};

/// The routes of the diagnostics.
constexpr std::array<ApiRoute, kDiagRouteCount> kDiagRoutes{{
    {kDiagPath, boot::HttpMethod::Get,
     commands::CommandId::Diag, kMaxBodyBytes},
}};

/// The routes of the analog domain.
constexpr std::array<ApiRoute, kAnalogRouteCount> kAnalogRoutes{{
    {kAnalogOnPath, boot::HttpMethod::Post,
     commands::CommandId::AnalogOn, kMaxBodyBytes},
    {kAnalogOffPath, boot::HttpMethod::Post,
     commands::CommandId::AnalogOff, kMaxBodyBytes},
    {kAnalogAutoOnPath, boot::HttpMethod::Post,
     commands::CommandId::AnalogAutoOn, kMaxBodyBytes},
    {kAnalogAutoOffPath, boot::HttpMethod::Post,
     commands::CommandId::AnalogAutoOff, kMaxBodyBytes},
    {kListenStopPath, boot::HttpMethod::Post,
     commands::CommandId::AnalogOff, kMaxBodyBytes},
}};

/// The routes of Wi-Fi answered on the server task.
constexpr std::array<ApiRoute, kWifiRouteCount> kWifiRoutes{{
    {kWifiPath, boot::HttpMethod::Post, commands::CommandId::WifiSet},
    {kWifiResetPath, boot::HttpMethod::Post,
     commands::CommandId::WifiForget},
}};

/// The routes of the system answered on the server task.
constexpr std::array<ApiRoute, kSystemControlRouteCount>
    kSystemControlRoutes{{
    {kSystemSafePath, boot::HttpMethod::Post,
     commands::CommandId::SafeRestart},
    {kSystemPowerPath, boot::HttpMethod::Get,
     commands::CommandId::SystemRead},
    {kSystemPowerPath, boot::HttpMethod::Post,
     commands::CommandId::PowerControl},
    {kBatteryYesPath, boot::HttpMethod::Post,
     commands::CommandId::BatteryFittedSet},
    {kBatteryNoPath, boot::HttpMethod::Post,
     commands::CommandId::BatteryFittedSet},
    {kSystemVersionPath, boot::HttpMethod::Get, commands::CommandId::Status},
}};

/// The battery reading.
constexpr std::array<ApiRoute, kBatteryRouteCount> kBatteryRoutes{{
    {kSystemBatteryPath, boot::HttpMethod::Get,
     commands::CommandId::SystemRead},
}};

/// The electrical reading.
constexpr std::array<ApiRoute, kElectricalRouteCount> kElectricalRoutes{{
    {kSystemElectricalPath, boot::HttpMethod::Get,
     commands::CommandId::SystemRead},
}};

/// The format of a missing filesystem: a POST only, never over BLE.
constexpr std::array<ApiRoute, kFsRouteCount> kFsRoutes{{
    {kFsFormatPath, boot::HttpMethod::Post, commands::CommandId::FsFormat},
}};

/// The routes of Wi-Fi and system answered on the server task.
constexpr std::array<ApiRoute, kSystemRouteCount> kSystemRoutes =
    joinRows(kWifiRoutes, kSystemControlRoutes, kBatteryRoutes,
             kElectricalRoutes, kFsRoutes);

/// The routes of the sleep timer: the feature "timer".
constexpr std::array<ApiRoute, kSleepRouteCount> kSleepRoutes{{
    {kSystemSleepPath, boot::HttpMethod::Get,
     commands::CommandId::TimerRead},
    {kSystemSleepPath, boot::HttpMethod::Post,
     commands::CommandId::TimerWrite},
}};

/// The routes of the alarms: the feature "alarms".
constexpr std::array<ApiRoute, kAlarmRouteCount> kAlarmRoutes{{
    {kAlarmsPath, boot::HttpMethod::Get, commands::CommandId::TimerRead},
    {kAlarmsPath, boot::HttpMethod::Put, commands::CommandId::TimerWrite,
     kAlarmBodyBytes},
}};

/// The routes of the sleep timer and of the alarms, in the order of the
/// timer endpoints of the server.
constexpr std::array<ApiRoute, kSleepAlarmRouteCount> kSleepAlarmRoutes =
    joinRows(kSleepRoutes, kAlarmRoutes);

/// The routes of the clock.
constexpr std::array<ApiRoute, kClockRouteCount> kClockRoutes{{
    {kClockPath, boot::HttpMethod::Get, commands::CommandId::ClockRead},
    {kClockPath, boot::HttpMethod::Post, commands::CommandId::ClockWrite},
}};

/// The routes of the timers and the clock.
constexpr std::array<ApiRoute, kTimerRouteCount> kTimerRoutes =
    joinRows(kSleepAlarmRoutes, kClockRoutes);

/// The extended routes of the radio.
constexpr std::array<ApiRoute, kRadioRouteCount> kRadioRoutes{{
    {kTunerAfPath, boot::HttpMethod::Get, commands::CommandId::RadioRead},
    {kTunerAfPath, boot::HttpMethod::Post,
     commands::CommandId::RadioControl},
    {kTunerSignalPath, boot::HttpMethod::Get,
     commands::CommandId::RadioRead},
    {kTunerSpectrumPath, boot::HttpMethod::Get,
     commands::CommandId::RadioRead},
    {kTunerSpectrumPath, boot::HttpMethod::Post,
     commands::CommandId::RadioControl},
    {kTunerAntennaPath, boot::HttpMethod::Post,
     commands::CommandId::RadioCalibrate},
    {kTunerCurvePath, boot::HttpMethod::Get, commands::CommandId::RadioRead},
    {kTunerCurvePath, boot::HttpMethod::Post,
     commands::CommandId::RadioCalibrate},
    {kTunerCurveCancelPath, boot::HttpMethod::Post,
     commands::CommandId::RadioCalibrate},
    {kTunerCurveApplyPath, boot::HttpMethod::Post,
     commands::CommandId::RadioCalibrate},
    {kTunerCurveFactoryPath, boot::HttpMethod::Post,
     commands::CommandId::RadioCalibrate},
    {kTunerXtalJobPath, boot::HttpMethod::Get,
     commands::CommandId::RadioRead},
    {kTunerXtalJobPath, boot::HttpMethod::Post,
     commands::CommandId::RadioCalibrate},
    {kTunerXtalJobCancelPath, boot::HttpMethod::Post,
     commands::CommandId::RadioCalibrate},
    {kTunerXtalJobFactoryPath, boot::HttpMethod::Post,
     commands::CommandId::RadioCalibrate},
}};

/// The routes of the sound and of the DSP.
constexpr std::array<ApiRoute, kDspRouteCount> kDspRoutes{{
    {kStereoEnhancePath, boot::HttpMethod::Post,
     commands::CommandId::AudioWrite},
    {kBassEnhancePath, boot::HttpMethod::Post,
     commands::CommandId::AudioWrite},
    {kBeepPath, boot::HttpMethod::Post, commands::CommandId::AudioWrite},
    {kAudioResetPath, boot::HttpMethod::Post,
     commands::CommandId::AudioWrite},
    {kAudioLevelsPath, boot::HttpMethod::Get, commands::CommandId::DspRead},
    {kDspVuPath, boot::HttpMethod::Get, commands::CommandId::DspRead},
    {kDspParamsPath, boot::HttpMethod::Get, commands::CommandId::DspRead},
    {kDspParamPath, boot::HttpMethod::Put, commands::CommandId::DspWrite},
    {kDspFeaturesPath, boot::HttpMethod::Get, commands::CommandId::DspRead},
    {kDspFeaturesPath, boot::HttpMethod::Put, commands::CommandId::DspWrite,
     kDspFeaturesBodyBytes},
    {kPresetsPath, boot::HttpMethod::Get, commands::CommandId::AudioRead},
    {kPresetApplyPath, boot::HttpMethod::Post, commands::CommandId::AudioWrite},
    {kPresetSavePath, boot::HttpMethod::Post, commands::CommandId::AudioWrite},
    {kPresetDeletePath, boot::HttpMethod::Post,
     commands::CommandId::AudioWrite},
    {kPresetDefaultsPath, boot::HttpMethod::Post,
     commands::CommandId::AudioWrite},
    {kBridgeOnPath, boot::HttpMethod::Post, commands::CommandId::BridgeOpen},
    {kBridgeOffPath, boot::HttpMethod::Post,
     commands::CommandId::BridgeClose},
    {kEspI2sPath, boot::HttpMethod::Get, commands::CommandId::Status},
    {kEspI2sOnPath, boot::HttpMethod::Post,
     commands::CommandId::BoardOptionWrite},
    {kEspI2sOffPath, boot::HttpMethod::Post,
     commands::CommandId::BoardOptionWrite},
    {kAudioMixerPath, boot::HttpMethod::Get, commands::CommandId::AudioRead},
    {kAudioMixerPath, boot::HttpMethod::Put, commands::CommandId::AudioWrite},
}};

/// The routes of the self boot EEPROM of the DSP.
/// Scenes of the v6 mixer.
constexpr std::array<ApiRoute, kSceneRouteCount> kSceneRoutes{{
    {kMixerScenesPath, boot::HttpMethod::Get, commands::CommandId::AudioRead},
    {kMixerScenesPath, boot::HttpMethod::Post,
     commands::CommandId::AudioWrite},
    {kMixerScenesPath, boot::HttpMethod::Put,
     commands::CommandId::AudioWrite},
    {kMixerScenesPath, boot::HttpMethod::Delete,
     commands::CommandId::AudioWrite},
}};

/// The v6 equalizer.
constexpr std::array<ApiRoute, kEqualizerRouteCount>
    kEqualizerRoutes{{
    {kAudioEqPath, boot::HttpMethod::Get, commands::CommandId::AudioRead},
    {kAudioEqPath, boot::HttpMethod::Put, commands::CommandId::AudioWrite,
     kEqualizerBodyBytes},
    {kAudioEqPath, boot::HttpMethod::Post, commands::CommandId::AudioWrite},
    {kAudioEqPath, boot::HttpMethod::Delete,
     commands::CommandId::AudioWrite},
}};

/// The outputs, in the order of dsp::MixerOutput.
constexpr std::array<ApiRoute, kOutputRouteCount> kOutputRoutes{{
    {kOutputSpeakerPath, boot::HttpMethod::Get,
     commands::CommandId::AudioRead},
    {kOutputSpeakerPath, boot::HttpMethod::Put,
     commands::CommandId::AudioWrite, kOutputBodyBytes},
    {kOutputToslinkPath, boot::HttpMethod::Get,
     commands::CommandId::AudioRead},
    {kOutputToslinkPath, boot::HttpMethod::Put,
     commands::CommandId::AudioWrite, kOutputBodyBytes},
    {kOutputEsp32Path, boot::HttpMethod::Get,
     commands::CommandId::AudioRead},
    {kOutputEsp32Path, boot::HttpMethod::Put,
     commands::CommandId::AudioWrite, kOutputBodyBytes},
}};

/// Every row of the v6 sound besides the mixer.
constexpr std::array<ApiRoute, kSoundV6RouteCount> kSoundV6Routes =
    joinRows(kSceneRoutes, kEqualizerRoutes, kOutputRoutes);

constexpr std::array<ApiRoute, kDspEepromRouteCount> kDspEepromRoutes{{
    {kDspEepromPath, boot::HttpMethod::Get, commands::CommandId::AudioRead},
    {kDspEepromReadPath, boot::HttpMethod::Post,
     commands::CommandId::DspEepromRead},
}};

/// The Bluetooth routes answered on the server task.
constexpr std::array<ApiRoute, kBluetoothRouteCount> kBluetoothRoutes{{
    {kBtStatusPath, boot::HttpMethod::Get,
     commands::CommandId::BluetoothRead},
    {kBtPairedPath, boot::HttpMethod::Get,
     commands::CommandId::BluetoothRead},
    {kBtCodecPath, boot::HttpMethod::Get,
     commands::CommandId::BluetoothRead},
    {kBtSpeakerPath, boot::HttpMethod::Get,
     commands::CommandId::BluetoothRead},
    {kBtPairPath, boot::HttpMethod::Post,
     commands::CommandId::BluetoothControl},
    {kBtPairStopPath, boot::HttpMethod::Post,
     commands::CommandId::BluetoothControl},
    {kBtDisconnectPath, boot::HttpMethod::Post,
     commands::CommandId::BluetoothControl},
    {kBtSpeakerPath, boot::HttpMethod::Post,
     commands::CommandId::BluetoothControl},
    {kBtSpeakerPath, boot::HttpMethod::Delete,
     commands::CommandId::BluetoothControl},
    {kBtAutoReconnectPath, boot::HttpMethod::Post,
     commands::CommandId::BluetoothControl},
    {kBtCodecPath, boot::HttpMethod::Post,
     commands::CommandId::BluetoothControl},
}};

/// The route that sends a binary body in blocks; its own handler serves it.
constexpr std::array<ApiRoute, kSlideRouteCount> kSlideRoutes{{
    {kTunerSlidePath, boot::HttpMethod::Get,
     commands::CommandId::RadioRead},
}};

/// The page of the board at the root.
constexpr std::array<ApiRoute, 1> kRootPageRoutes{{
    {kPagePath, boot::HttpMethod::Get, commands::CommandId::Status},
}};

/// The page that updates the radio from the site.
constexpr std::array<ApiRoute, 1> kUpdatePageRoutes{{
    {kUpdatePath, boot::HttpMethod::Get, commands::CommandId::Status},
}};

/// The page that gives the radio its Wi-Fi network.
constexpr std::array<ApiRoute, 1> kSetupPageRoutes{{
    {kSetupPath, boot::HttpMethod::Get, commands::CommandId::Status},
}};

/// The pages; their own handler serves them and asks no gate, so their rows
/// name the read-only status command.
constexpr std::array<ApiRoute, kPageRouteCount> kPageRoutes =
    joinRows(kRootPageRoutes, kUpdatePageRoutes, kSetupPageRoutes);

/// The Wi-Fi routes completed by the long worker.
constexpr std::array<ApiRoute, kWifiLongRouteCount> kWifiLongRoutes{{
    {kWifiScanPath, boot::HttpMethod::Post,
     commands::CommandId::NetworkRead},
}};

/// The radio routes completed by the long worker.
constexpr std::array<ApiRoute, kTunerLongRouteCount> kTunerLongRoutes{{
    {kTunerSeekPath, boot::HttpMethod::Post,
     commands::CommandId::RadioControl, kMaxBodyBytes},
    {kTunerScanPath, boot::HttpMethod::Post,
     commands::CommandId::RadioControl},
    {kTunerFullScanPath, boot::HttpMethod::Post,
     commands::CommandId::RadioControl},
    {kTunerXtalMeasurePath, boot::HttpMethod::Post,
     commands::CommandId::RadioCalibrate},
    {kTunerXtalCalibratePath, boot::HttpMethod::Post,
     commands::CommandId::RadioCalibrate},
}};

/// The Bluetooth routes completed by the long worker.
constexpr std::array<ApiRoute, kBluetoothLongRouteCount>
    kBluetoothLongRoutes{{
    {kBtEnablePath, boot::HttpMethod::Post,
     commands::CommandId::BluetoothControl},
    {kBtDisablePath, boot::HttpMethod::Post,
     commands::CommandId::BluetoothControl},
    {kBtScanPath, boot::HttpMethod::Post,
     commands::CommandId::BluetoothControl},
    {kBtConnectPath, boot::HttpMethod::Post,
     commands::CommandId::BluetoothControl},
    {kBtReconnectPath, boot::HttpMethod::Post,
     commands::CommandId::BluetoothControl},
}};

/// The routes completed by the long worker.
constexpr std::array<ApiRoute, kLongRouteCount> kLongRoutes =
    joinRows(kWifiLongRoutes, kTunerLongRoutes, kBluetoothLongRoutes);

/// Every route, in the order they are registered: the long ones come last.
/// The checks below hold for the tables taken together.
constexpr std::array<ApiRoute, kApiRouteCount> kApiRouteTable = joinRows(
    kTunerRoutes, kAudioRoutes, kStationRoutes, kDiagRoutes, kAnalogRoutes,
    kSystemRoutes, kTimerRoutes, kRadioRoutes, kDspRoutes,
    kDspEepromRoutes, kBluetoothRoutes, kSoundV6Routes, kSlideRoutes,
    kPageRoutes, kLongRoutes);

/// True when every GET row has a command that changes nothing. A command
/// missing from the registry counts as changing something.
// uses-cert: stamp GOLD DF25-E6D6-A834-2D47
constexpr bool getRoutesReadOnly(std::span<const ApiRoute> routes)
{
    for (const ApiRoute& route : routes) {
        const auto rule = commands::findRule(route.command);
        const bool reads =
            rule && rule->sideEffect == commands::SideEffect::ReadOnly;
        if (route.method == boot::HttpMethod::Get && !reads) {
            return false;
        }
    }
    return true;
}

/// True when the registry admits every row's command over HTTP.
// uses-cert: stamp GOLD 7B1D-0C88-1875-EC92
constexpr bool routesAllowedOverHttp(std::span<const ApiRoute> routes)
{
    for (const ApiRoute& route : routes) {
        if (commands::allows(route.command, commands::Channel::Http) !=
            commands::Verdict::Allowed) {
            return false;
        }
    }
    return true;
}

/// True when no two rows share both path and method.
// uses-cert: stamp GOLD 3573-C4EB-1CE6-0E3E
constexpr bool routesUnique(std::span<const ApiRoute> routes)
{
    for (std::size_t first = 0; first < routes.size(); ++first) {
        for (const ApiRoute& other : routes.subspan(first + 1)) {
            if (routes[first].method == other.method &&
                std::string_view(routes[first].path) == other.path) {
                return false;
            }
        }
    }
    return true;
}

static_assert(getRoutesReadOnly(kApiRouteTable),
              "a GET route must not change state");
static_assert(routesAllowedOverHttp(kApiRouteTable),
              "every route command must be admitted over HTTP");
static_assert(routesUnique(kApiRouteTable),
              "a path and method must appear once");

}  // namespace api
