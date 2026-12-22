// uses-cert: stamp-file GOLD 0C4D-597E-582E-3701
/// @file
/// The endpoints of the analog domain: power it and store the preference.
/// Every change goes through the command layer, which alone creates tokens.
#pragma once

#include "api/command_gate.hpp"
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
// uses-cert: stamp GOLD DF5F-1B49-32FB-9C31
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
// uses-cert: stamp GOLD A6F3-392A-4782-2358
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
/// (NotPowered) or 500 pin_error (any other).
// uses-cert: stamp GOLD 24F0-8378-D80F-D355
class AnalogPowerEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route of one direction over the ports.
    // uses-cert: stamp GOLD 9398-396A-FF63-3351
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
// uses-cert: stamp GOLD 2D38-4C52-5AC9-85D2
class AnalogAutoEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route of one value over the ports.
    // uses-cert: stamp GOLD 7161-3C85-EC9F-5C82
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

}  // namespace api
