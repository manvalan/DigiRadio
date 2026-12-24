// uses-cert: stamp-file GOLD AEED-1B9C-F2A2-96E2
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
// uses-cert: stamp GOLD FBB0-F802-6BAD-5673
class SleepTimerEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the mailbox, which must outlive the endpoint.
    // uses-cert: stamp GOLD CC1A-09CC-65C1-2E56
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
