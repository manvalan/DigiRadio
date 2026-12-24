// uses-cert: stamp-file GOLD 41F7-4C50-4CDF-F500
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
                                        api::kBluetoothRouteCount;

/// The endpoints of the tuner, audio, station, diagnostics and analog rows.
/// The audio profile and the station list appear twice: one row to read and
/// one to write.
// uses-cert: stamp GOLD 9E85-FBCA-4C5C-E93F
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
            &analog.autoOn,          &analog.autoOff};
}

/// The endpoints of the Wi-Fi and system rows.
// uses-cert: stamp GOLD 5656-6E76-6EFB-4A78
std::array<boot::IEndpoint*, api::kSystemRouteCount> systemRows(
    const SystemApiEndpoints& system)
{
    return {&system.wifiProvision, &system.wifiReset, &system.safe,
            &system.power,         &system.power,
            &system.battery.yes,   &system.battery.no,
            &system.version,       &system.battery.reading};
}

/// The endpoints of the timer and clock rows.
// uses-cert: stamp GOLD 9563-52E9-408E-CC1F
std::array<boot::IEndpoint*, api::kTimerRouteCount> timerRows(
    const TimerApiEndpoints& timer)
{
    return {&timer.sleep,         &timer.sleep, &timer.alarms,
            &timer.alarmRefusal,  &timer.clock, &timer.clock};
}

/// The endpoints of the extended radio rows.
// uses-cert: stamp GOLD 7EA0-A89B-E7D5-330B
std::array<boot::IEndpoint*, api::kRadioRouteCount> radioRows(
    const RadioApiEndpoints& radio)
{
    return {&radio.follow, &radio.follow, &radio.signal, &radio.spectrum,
            &radio.spectrum, &radio.antenna};
}

/// The endpoints of the sound and DSP rows.
// uses-cert: stamp GOLD 6AF0-AEDC-BFD4-7C82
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
            &audio.mixer,  &audio.mixer};
}

/// The endpoints of the DSP EEPROM rows: one reports, one reads.
// uses-cert: stamp GOLD 0E0D-CA21-7BB1-6679
std::array<boot::IEndpoint*, api::kDspEepromRouteCount> eepromRows(
    const DspApiEndpoints& dsp)
{
    return {&dsp.eeprom, &dsp.eeprom};
}

/// The endpoints of the Bluetooth rows.
// uses-cert: stamp GOLD 6534-0AE0-B12F-C57F
std::array<boot::IEndpoint*, api::kBluetoothRouteCount> bluetoothRows(
    const BluetoothApiEndpoints& bt)
{
    const BluetoothCommandEndpoints& drive = bt.commands;
    return {&bt.status,        &bt.paired,      &bt.codec,
            &bt.speaker,       &drive.pair,     &drive.pairStop,
            &drive.disconnect, &bt.speaker,     &bt.speaker,
            &drive.autoReconnect, &bt.codec};
}

/// Puts the endpoints in the order of the table rows.
// uses-cert: stamp GOLD 6E42-2BB1-5124-D942
RowEndpoints inRowOrder(const ApiEndpoints& endpoints)
{
    return api::joinRows(coreRows(endpoints), systemRows(endpoints.system),
                         timerRows(endpoints.timer),
                         radioRows(endpoints.tuner.radio),
                         soundRows(endpoints.audio),
                         eepromRows(endpoints.audio.dsp),
                         bluetoothRows(endpoints.audio.bluetooth));
}

/// Builds the route of each row over its endpoint.
template <std::size_t... Row>
// uses-cert: stamp GOLD D5FD-016D-FD17-7969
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
// uses-cert: stamp GOLD 017F-9F97-984C-1B88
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
// uses-cert: stamp GOLD DB00-C256-C2C0-7066
std::array<LongRoute, api::kLongRouteCount> makeLongRoutes(
    const LongApiParts& parts, std::index_sequence<Row...>)
{
    const LongEndpoints endpoints = inLongRowOrder(parts);
    return {LongRoute(*endpoints[Row], parts.worker, parts.deferring,
                      api::kLongRoutes[Row])...};
}

}  // namespace

// uses-cert: stamp GOLD AD07-5B76-34E3-F9DF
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

// uses-cert: stamp GOLD D272-2B47-7CC5-9CCB
std::expected<void, boot::BootError> ApiServer::start()
{
    for (std::size_t row = 0; row < api::kApiRouteTable.size(); ++row) {
        const api::ApiRoute& route = api::kApiRouteTable[row];
        if (!http_.registerRoute(route.path, route.method, handlerOf(row))) {
            return std::unexpected(boot::BootError::ListenFailed);
        }
    }
    return {};
}

// uses-cert: stamp GOLD C590-DB43-A4EB-DE39
bool ApiServer::isServing() const noexcept
{
    return slide_.served() ||
           std::ranges::any_of(pages_, &StaticPageRoute::served) ||
           std::ranges::any_of(routes_, &boot_shell::EndpointRoute::served) ||
           std::ranges::any_of(longRoutes_, &LongRoute::served);
}

// uses-cert: stamp GOLD F9F5-9F66-6A05-5859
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
