// uses-cert: stamp-file GOLD 4387-DD9C-4502-8D28
/// @file
/// Composition of the application API: its routes, the stand-ins of the
/// parts not composed yet and the worker of the long routes.
#include "wiring.hpp"

#include "net_shell/idf_board_page.hpp"

namespace firmware {
namespace {

/// The four tuner routes over the radio; the extended radio routes are not
/// composed in this image.
// uses-cert: stamp GOLD 4573-23AF-8685-E9C5
net_shell::TunerApiEndpoints tunerRoutesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    return net_shell::TunerApiEndpoints{
        .status = api.play.tuner.status,
        .services = api.play.tuner.services,
        .tune = api.play.tuner.tune,
        .play = api.play.tuner.play,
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

/// The audio profile over the DSP and the two level routes; the other sound
/// routes are not composed in this image.
// uses-cert: stamp GOLD 293B-11A5-446D-90E0
net_shell::AudioApiEndpoints audioRoutesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    return net_shell::AudioApiEndpoints{
        .profile = api.play.profile,
        .enhancement = {api.play.enhance.stereo, api.play.enhance.bass,
                        none, none},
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

/// The routes of the application API: diagnostics, analog, tuner, audio
/// profile and enhancement levels are composed.
// uses-cert: stamp GOLD 7BAE-9547-E59C-2730
net_shell::ApiEndpoints routesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    return net_shell::ApiEndpoints{
        .tuner = tunerRoutesOf(api),
        .audio = audioRoutesOf(api),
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

/// Both levels go to the same port, which keeps the sound as it is.
// uses-cert: stamp GOLD F953-6FDF-7371-FCE8
EnhanceRoutes::EnhanceRoutes(const api::ICommandGate& gate) noexcept
    : stereo(port, gate, api::EnhanceKind::Stereo),
      bass(port, gate, api::EnhanceKind::Bass)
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
// uses-cert: stamp GOLD 8F8E-5BEC-848E-AA53
ApiSide::ApiSide(const ServicesParts& parts, PowerStores& power,
                 const PlayPorts& ports)
    : diag(parts, gate),
      analog(api::AnalogPowerPorts{power.dispatcher, power.side.control(),
                                   parts.link.clock, gate},
             api::AnalogAutoPorts{power.dispatcher, power.preference, gate}),
      play(ports, gate),
      longWork(parts.link.tasks, parts.run),
      server(parts.http, routesOf(*this), longPartsOf(*this))
{
}

}  // namespace firmware
