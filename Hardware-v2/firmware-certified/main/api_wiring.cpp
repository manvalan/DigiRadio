// uses-cert: stamp-file GOLD 72E7-CB2A-FD95-1F8D
/// @file
/// Composition of the application API: its routes, the stand-ins of the
/// parts not composed yet and the worker of the long routes.
#include "wiring.hpp"

#include "net_shell/idf_board_page.hpp"

namespace firmware {
namespace {

/// The tuner and the extended radio routes, not composed in this image.
// uses-cert: stamp GOLD 2EB2-47BB-65B3-303D
net_shell::TunerApiEndpoints tunerRoutesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    return net_shell::TunerApiEndpoints{
        .status = none,
        .services = none,
        .tune = none,
        .play = none,
        .radio = {.follow = none,
                  .signal = none,
                  .spectrum = none,
                  .slide = {api.notComposed.slide, api.gate},
                  .antenna = none}};
}

/// The DSP routes, not composed in this image.
// uses-cert: stamp GOLD 4674-E4F4-C8EA-E972
net_shell::DspApiEndpoints dspRoutesOf(boot::IEndpoint& none)
{
    return net_shell::DspApiEndpoints{.levels = none,
                                      .vu = none,
                                      .params = none,
                                      .features = none,
                                      .bridgeOn = none,
                                      .bridgeOff = none,
                                      .eeprom = none};
}

/// The Bluetooth routes, not composed in this image.
// uses-cert: stamp GOLD 1130-6FB6-13D5-BFA0
net_shell::BluetoothApiEndpoints bluetoothRoutesOf(boot::IEndpoint& none)
{
    return net_shell::BluetoothApiEndpoints{
        .status = none,
        .paired = none,
        .codec = none,
        .speaker = none,
        .commands = {.pair = none,
                     .pairStop = none,
                     .disconnect = none,
                     .autoReconnect = none}};
}

/// The sound routes, not composed in this image.
// uses-cert: stamp GOLD 7367-536E-CFBB-A4A6
net_shell::AudioApiEndpoints audioRoutesOf(boot::IEndpoint& none)
{
    return net_shell::AudioApiEndpoints{
        .profile = none,
        .enhancement = {none, none, none, none},
        .dsp = dspRoutesOf(none),
        .presets = {none, none, none, none, none},
        .espI2s = {none, none, none},
        .bluetooth = bluetoothRoutesOf(none)};
}

/// The Wi-Fi and system routes, not composed in this image, and the board
/// page served at GET /.
// uses-cert: stamp GOLD 8D51-A8D2-668C-BF51
net_shell::SystemApiEndpoints systemRoutesOf(boot::IEndpoint& none)
{
    return net_shell::SystemApiEndpoints{.wifiProvision = none,
                                         .wifiReset = none,
                                         .safe = none,
                                         .power = none,
                                         .batteryYes = none,
                                         .batteryNo = none,
                                         .page = net_shell::boardPage()};
}

/// The routes of the application API: diagnostics, analog and tuner are
/// composed.
// uses-cert: stamp GOLD 7672-2E59-7A16-2C96
net_shell::ApiEndpoints routesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    return net_shell::ApiEndpoints{
        .tuner = tunerRoutesOf(api),
        .audio = audioRoutesOf(none),
        .stations = {none, none, none, none, none},
        .diag = api.diag.endpoint,
        .analog = {api.analog.on, api.analog.off, api.analog.autoOn,
                   api.analog.autoOff},
        .system = systemRoutesOf(none),
        .timer = {none, none, none, none}};
}

/// The long routes, every one refused as not composed in this image.
// uses-cert: stamp GOLD DA5B-4FD2-32D1-A840
net_shell::LongApiParts longPartsOf(ApiSide& api)
{
    api::ILongEndpoint& none = api.notComposed.longRoute;
    return net_shell::LongApiParts{
        .worker = api.longWork.worker,
        .deferring = api.longWork.deferring,
        .wifiScan = none,
        .radio = {none, none, none, none, none},
        .bluetooth = {none, none, none, none, none}};
}

}  // namespace

/// Power on and off go to the control; the automatic power-on to the
/// stored preference.
// uses-cert: stamp GOLD 7C0D-E8BA-8DB0-B2B9
AnalogRoutes::AnalogRoutes(const api::AnalogPowerPorts& power,
                           const api::AnalogAutoPorts& automatic) noexcept
    : on(power, api::AnalogSwitch::On),
      off(power, api::AnalogSwitch::Off),
      autoOn(automatic, api::AnalogSwitch::On),
      autoOff(automatic, api::AnalogSwitch::Off)
{
}

/// The worker beats nowhere: it waits for work and stops with the board.
// uses-cert: stamp GOLD 5A6D-A247-0C2F-6C1B
LongSide::LongSide(boot_shell::IEspTaskApi& tasks,
                   const boot::IRunCondition& run) noexcept
    : worker(tasks, signal, run)
{
}

/// The diagnostics read the self-test, the peripherals and the identity.
// uses-cert: stamp GOLD 4519-7318-F529-0DA8
DiagRoute::DiagRoute(const ServicesParts& parts,
                     const api::ICommandGate& gate)
    : source(composition::DiagSources{parts.diagnostics.checks,
                                      parts.diagnostics.peripherals,
                                      parts.identity}),
      endpoint(source, gate)
{
}

/// The routes read the diagnostics and the analog side; the server takes
/// every route, the long ones through the worker.
// uses-cert: stamp GOLD E806-32E8-6BD8-9C86
ApiSide::ApiSide(const ServicesParts& parts, PowerStores& power,
                 api::ITunerControl& tuner)
    : diag(parts, gate),
      analog(api::AnalogPowerPorts{power.dispatcher, power.side.control(),
                                   parts.link.clock, gate},
             api::AnalogAutoPorts{power.dispatcher, power.preference, gate}),
      tuner(tuner, gate),
      longWork(parts.link.tasks, parts.run),
      server(parts.http, routesOf(*this), longPartsOf(*this))
{
}

}  // namespace firmware
