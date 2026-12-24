// uses-cert: stamp-file GOLD 7E04-DB97-3A8F-2C7C
/// @file
/// GET and POST /api/system/sleep: the timer to the switch-off.
#pragma once

#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"
#include "svc/sleep_ports.hpp"

namespace api {

/// Reads and drives the sleep. A POST answers what was asked, since the
/// sleep task takes the request later; an empty body is 400 empty_body, any
/// other refused one 400 invalid_minutes, a start with the analog section
/// off 503 analog_off.
// uses-cert: stamp GOLD E8DD-FDF0-45D2-BFAB
class SleepTimerEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the mailbox, which must outlive the endpoint.
    // uses-cert: stamp GOLD ADB0-FC53-9E3B-4B10
    SleepTimerEndpoint(svc::ISleepControl& port,
                       const ICommandGate& gate) noexcept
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
    [[nodiscard]] boot::HttpResponse ask(const svc::SleepRequest& wanted);

    svc::ISleepControl& port_;
    const ICommandGate& gate_;
};

}  // namespace api
