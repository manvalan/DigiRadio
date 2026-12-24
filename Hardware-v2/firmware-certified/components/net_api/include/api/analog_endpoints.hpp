// uses-cert: stamp-file GOLD 3068-C697-A2CA-BBDD
/// @file
/// The endpoints of the analog domain: power it and store the preference.
/// Every change goes through the command layer, which alone creates tokens.
#pragma once

#include "api/command_gate.hpp"
#include "api/listen_stop.hpp"
#include "boot/endpoint.hpp"
#include "commands/command_dispatcher.hpp"
#include "core/monotonic_clock.hpp"
#include "power/i_analog_control.hpp"
#include "power/i_analog_preference.hpp"

namespace api {

/// What a route asks of the domain or of its preference.
enum class AnalogSwitch {
    /// Power on, or power on by itself after boot.
    On,
    /// Power off, or only on a command.
    Off,
};

/// What the power routes use; everything outlives the endpoints.
// uses-cert: stamp GOLD C4AE-8F9E-AB7B-F06A
struct AnalogPowerPorts {
    /// The command layer.
    const commands::CommandDispatcher& dispatcher;
    /// The switch of the domain.
    power::IAnalogControl& control;
    /// Time of the command.
    const core::IMonotonicClock& clock;
    /// The command gate.
    const ICommandGate& gate;
};

/// What the preference routes use; everything outlives the endpoints.
// uses-cert: stamp GOLD 8BFB-D257-F854-B18C
struct AnalogAutoPorts {
    /// The command layer.
    const commands::CommandDispatcher& dispatcher;
    /// The stored preference.
    power::IAnalogPreference& preference;
    /// The command gate.
    const ICommandGate& gate;
};

/// POST /api/analog/on or off. The body is not read. Success answers
/// {"status":"on"} or "off"; a failure of the command answers 403
/// forbidden (Denied), 409 ota_in_progress, 409 charge_not_safe
/// (NotPowered), 409 battery_critical or 500 pin_error (any other).
// uses-cert: stamp GOLD A14E-D6B4-8FBB-F41D
class AnalogPowerEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route of one direction over the ports.
    // uses-cert: stamp GOLD 358E-23B1-3148-93B3
    AnalogPowerEndpoint(const AnalogPowerPorts& ports,
                        AnalogSwitch wanted) noexcept
        : ports_(ports), wanted_(wanted)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    AnalogPowerPorts ports_;
    AnalogSwitch wanted_;
};

/// POST /api/analog/auto/on or off. The body is not read. Success answers
/// the preference now stored; failures answer as the power routes do.
// uses-cert: stamp GOLD F987-9BF2-7305-EABA
class AnalogAutoEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route of one value over the ports.
    // uses-cert: stamp GOLD EADF-5CA1-2B6D-FFAE
    AnalogAutoEndpoint(const AnalogAutoPorts& ports,
                       AnalogSwitch wanted) noexcept
        : ports_(ports), wanted_(wanted)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    AnalogAutoPorts ports_;
    AnalogSwitch wanted_;
};

/// What the stop routes use; everything outlives the endpoints.
// uses-cert: stamp GOLD 8CC4-6534-D196-56AA
struct ListenStopPorts {
    /// The ordered switch-off: mute first, then the supplies.
    IListenStop& stop;
    /// Time of the command.
    const core::IMonotonicClock& clock;
    /// The command gate, asked for AnalogOff.
    const ICommandGate& gate;
};

/// POST /api/listen/stop and POST /api/analog/off: the stop of a person.
/// The body is not read. 202 {"status":"stopping"} while the output mutes
/// before the supplies go off, 200 {"status":"off"} when the domain was
/// already off; both store the preference Off. A failure answers as
/// POST /api/analog/on does (see api/platform_answers.hpp).
// uses-cert: stamp GOLD D14A-0528-D6E9-769F
class ListenStopEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the ports.
    // uses-cert: stamp GOLD C574-0DB3-841E-643C
    explicit ListenStopEndpoint(const ListenStopPorts& ports) noexcept
        : ports_(ports)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    ListenStopPorts ports_;
};

}  // namespace api
