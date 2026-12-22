// uses-cert: stamp-file GOLD DFFC-F907-F323-5D07
/// @file
/// GET and POST /api/system/power: the soft standby.
#pragma once

#include "api/command_gate.hpp"
#include "api/standby_control.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// Reads and changes the standby. GET and a successful POST answer
/// {"state":…}; a change the device refuses is 500 dsp_failed, waking with
/// the analog section off 503 analog_off. It creates no command token.
// uses-cert: stamp GOLD 7B0D-7FD5-17F3-ED35
class PowerEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD 84D7-2C23-6495-21B2
    PowerEndpoint(IStandbyControl& port, const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse read(
        const boot::HttpRequest& request) const;
    [[nodiscard]] boot::HttpResponse write(const boot::HttpRequest& request);

    IStandbyControl& port_;
    const ICommandGate& gate_;
};

}  // namespace api
