// uses-cert: stamp-file GOLD C55E-EA2A-25B6-A0E8
/// @file
/// One endpoint route per table row, registered in table order.

#include "net_shell/api_server.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <expected>
#include <utility>


namespace net_shell {

namespace {

/// The endpoint of every row answered on the server task, in the order of
/// api::kApiRouteTable.
using RowEndpoints =
    std::array<boot::IEndpoint*, api::kEndpointRouteCount>;

/// Rows of the tables that were served before the extended routes.
constexpr std::size_t kCoreRouteCount = api::kEndpointRouteCount -
                                        api::kSystemRouteCount -
                                        api::kTimerRouteCount -
                                        api::kRadioRouteCount -
                                        api::kDspRouteCount -
                                        api::kDspEepromRouteCount -
                                        api::kBluetoothRouteCount -
                                        api::kSoundV6RouteCount;

/// The endpoints of the tuner, audio, station, diagnostics and analog rows.
/// The audio profile and the station list appear twice: one row to read and
/// one to write.
// uses-cert: stamp GOLD BAA4-94F0-A997-3D6D
std::array<boot::IEndpoint*, kCoreRouteCount> coreRows(
    const ApiEndpoints& endpoints)
{
    const TunerApiEndpoints& tuner = endpoints.tuner;
    const StationApiEndpoints& stations = endpoints.stations;
    const AnalogApiEndpoints& analog = endpoints.analog;
    return {&tuner.status,           &tuner.services,
            &tuner.tune,             &tuner.play,
            &endpoints.audio.profile, &endpoints.audio.profile,
            &stations.list,
            &stations.list,          &stations.remove,
            &stations.reorder,       &stations.reset,
            &stations.tune,          &endpoints.diag,
            &analog.on,              &analog.off,
            &analog.autoOn,          &analog.autoOff,
            &analog.stop};
}

/// The endpoints of the Wi-Fi and system rows.
// uses-cert: stamp GOLD 5BDA-1505-4E54-60A8
std::array<boot::IEndpoint*, api::kSystemRouteCount> systemRows(
    const SystemApiEndpoints& system)
{
    return {&system.wifi.provision, &system.wifi.reset, &system.safe,
            &system.power,         &system.power,
            &system.battery.yes,   &system.battery.no,
            &system.version,       &system.battery.reading,
            &system.battery.electrical, &system.fsFormat};
}

/// The endpoints of the timer and clock rows.
// uses-cert: stamp GOLD F7C2-412E-A8B7-E098
std::array<boot::IEndpoint*, api::kTimerRouteCount> timerRows(
    const TimerApiEndpoints& timer)
{
    return {&timer.sleep,         &timer.sleep, &timer.alarms,
            &timer.alarmRefusal,  &timer.clock, &timer.clock};
}

/// The endpoints of the extended radio rows.
// uses-cert: stamp GOLD FDC2-4D40-A468-FCA6
std::array<boot::IEndpoint*, api::kRadioRouteCount> radioRows(
    const RadioApiEndpoints& radio)
{
    const CurveApiEndpoints& curve = radio.curve;
    const CrystalJobApiEndpoints& crystal = radio.crystal;
    return {&radio.follow,   &radio.follow,   &radio.signal,
            &radio.spectrum, &radio.spectrum, &radio.antenna,
            &curve.job,      &curve.job,      &curve.cancel,
            &curve.apply,    &curve.factory,  &crystal.job,
            &crystal.job,    &crystal.cancel, &crystal.factory};
}

/// The endpoints of the sound and DSP rows.
// uses-cert: stamp GOLD 61C2-5C10-ACC8-F04A
std::array<boot::IEndpoint*, api::kDspRouteCount> soundRows(
    const AudioApiEndpoints& audio)
{
    const EnhancementApiEndpoints& effects = audio.enhancement;
    const DspApiEndpoints& dsp = audio.dsp;
    const PresetApiEndpoints& presets = audio.presets;
    const EspI2sApiEndpoints& option = audio.espI2s;
    return {&effects.stereo, &effects.bass, &effects.beep, &effects.reset,
            &dsp.levels,     &dsp.vu,   &dsp.params,  &dsp.params,
            &dsp.features, &dsp.features, &presets.list, &presets.apply,
            &presets.save, &presets.erase,  &presets.defaults,
            &dsp.bridgeOn, &dsp.bridgeOff,
            &option.query, &option.on,      &option.off,
            &audio.mixing.mixer, &audio.mixing.mixer};
}

/// The endpoints of the DSP EEPROM rows: one reports, one reads.
// uses-cert: stamp GOLD 3507-40C3-298A-79DB
std::array<boot::IEndpoint*, api::kDspEepromRouteCount> eepromRows(
    const DspApiEndpoints& dsp)
{
    return {&dsp.eeprom, &dsp.eeprom};
}

/// The endpoints of the Bluetooth rows.
// uses-cert: stamp GOLD 6EBD-850F-AD78-5812
std::array<boot::IEndpoint*, api::kBluetoothRouteCount> bluetoothRows(
    const BluetoothApiEndpoints& bt)
{
    const BluetoothCommandEndpoints& drive = bt.commands;
    return {&bt.status,        &bt.paired,      &bt.codec,
            &bt.speaker,       &drive.pair,     &drive.pairStop,
            &drive.disconnect, &bt.speaker,     &bt.speaker,
            &drive.autoReconnect, &bt.codec};
}

/// The endpoints of the rows of scenes, equalizer and outputs.
// uses-cert: stamp GOLD 63BF-6E78-AFF9-799E
std::array<boot::IEndpoint*, api::kSoundV6RouteCount> soundV6Rows(
    const MixingApiEndpoints& mixing)
{
    boot::IEndpoint* const scenes = &mixing.scenes;
    boot::IEndpoint* const equalizer = &mixing.equalizer;
    return {scenes,          scenes,          scenes,
            scenes,          equalizer,       equalizer,
            equalizer,       equalizer,       &mixing.speaker,
            &mixing.speaker, &mixing.toslink, &mixing.toslink,
            &mixing.esp32,   &mixing.esp32};
}

/// Puts the endpoints in the order of the table rows.
// uses-cert: stamp GOLD DCC5-FE03-DD3E-E08D
RowEndpoints inRowOrder(const ApiEndpoints& endpoints)
{
    return api::joinRows(coreRows(endpoints), systemRows(endpoints.system),
                         timerRows(endpoints.timer),
                         radioRows(endpoints.tuner.radio),
                         soundRows(endpoints.audio),
                         eepromRows(endpoints.audio.dsp),
                         bluetoothRows(endpoints.audio.bluetooth),
                         soundV6Rows(endpoints.audio.mixing));
}

/// Builds the route of each row over its endpoint.
template <std::size_t... Row>
// uses-cert: stamp GOLD 26CB-486C-5A1E-3CBC
std::array<boot_shell::EndpointRoute, api::kEndpointRouteCount> makeRoutes(
    const RowEndpoints& endpoints, std::index_sequence<Row...>)
{
    return {boot_shell::EndpointRoute(
        *endpoints[Row], api::kApiRouteTable[Row].method,
        api::kApiRouteTable[Row].path,
        api::kApiRouteTable[Row].maxBody)...};
}

/// The endpoint of every long row, in the order of api::kLongRoutes.
using LongEndpoints =
    std::array<api::ILongEndpoint*, api::kLongRouteCount>;

/// Puts the long endpoints in the order of the table rows.
// uses-cert: stamp GOLD B32C-122B-2E7E-0B56
LongEndpoints inLongRowOrder(const LongApiParts& parts)
{
    const RadioLongEndpoints& radio = parts.radio;
    const BluetoothLongEndpoints& module = parts.bluetooth;
    return {&parts.wifiScan,      &radio.seek,       &radio.stationScan,
            &radio.bandScan,      &radio.xtalMeasure,
            &radio.xtalCalibrate, &module.enable,    &module.disable,
            &module.scan,         &module.connect,   &module.reconnect};
}

/// Builds the long route of each long row over its endpoint.
template <std::size_t... Row>
// uses-cert: stamp GOLD 489F-1C3E-21A2-2526
std::array<LongRoute, api::kLongRouteCount> makeLongRoutes(
    const LongApiParts& parts, std::index_sequence<Row...>)
{
    const LongEndpoints endpoints = inLongRowOrder(parts);
    return {LongRoute(*endpoints[Row], parts.worker, parts.deferring,
                      api::kLongRoutes[Row])...};
}

}  // namespace

// uses-cert: stamp GOLD 7BCF-61F1-D1A7-7CF2
ApiServer::ApiServer(boot_shell::IEspHttpApi& http,
                     const ApiEndpoints& endpoints,
                     const LongApiParts& parts)
    : http_(http),
      routes_(makeRoutes(
          inRowOrder(endpoints),
          std::make_index_sequence<api::kEndpointRouteCount>{})),
      slide_(endpoints.tuner.radio.slide.store,
             endpoints.tuner.radio.slide.gate),
      pages_{StaticPageRoute(endpoints.system.pages.board),
             StaticPageRoute(endpoints.system.pages.update),
             StaticPageRoute(endpoints.system.pages.setup)},
      longRoutes_(makeLongRoutes(
          parts, std::make_index_sequence<api::kLongRouteCount>{}))
{
}

// uses-cert: stamp GOLD DCED-3D31-8808-7599
std::expected<void, boot::BootError> ApiServer::start()
{
    for (; registered_ < api::kApiRouteTable.size(); ++registered_) {
        const api::ApiRoute& route = api::kApiRouteTable[registered_];
        if (!http_.registerRoute(route.path, route.method,
                                 handlerOf(registered_))) {
            return std::unexpected(boot::BootError::ListenFailed);
        }
    }
    return {};
}

// uses-cert: stamp GOLD 14F1-1F67-7949-1827
bool ApiServer::isServing() const noexcept
{
    return slide_.served() ||
           std::ranges::any_of(pages_, &StaticPageRoute::served) ||
           std::ranges::any_of(routes_, &boot_shell::EndpointRoute::served) ||
           std::ranges::any_of(longRoutes_, &LongRoute::served);
}

// uses-cert: stamp GOLD 9385-C27B-73F9-CE80
boot_shell::IEspHttpHandler& ApiServer::handlerOf(std::size_t row)
{
    if (row < routes_.size()) {
        return routes_[row];
    }
    const std::size_t pageRow = routes_.size() + api::kSlideRouteCount;
    if (row < pageRow) {
        return slide_;
    }
    if (row < pageRow + api::kPageRouteCount) {
        return pages_[row - pageRow];
    }
    return longRoutes_[row - pageRow - api::kPageRouteCount];
}

}  // namespace net_shell
