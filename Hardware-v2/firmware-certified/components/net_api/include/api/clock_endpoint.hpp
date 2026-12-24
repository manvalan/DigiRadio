// uses-cert: stamp-file GOLD 9A58-500B-DD78-3B75
/// @file
/// GET and POST /api/clock: the time of the device, and the time the app
/// gives it while it has no better one.
#pragma once

#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"
#include "core/monotonic_clock.hpp"
#include "svc/clock_view.hpp"
#include "svc/time_ports.hpp"

namespace api {

/// GET reports the clock. POST {"utc":N} offers it a sample of the app: 200,
/// or 409 better_source / rejected when the clock does not take it.
// uses-cert: stamp GOLD B0F2-6777-FA51-8869
class ClockEndpoint final : public boot::IEndpoint {
public:
    /// All ports must outlive the endpoint.
    // uses-cert: stamp GOLD C3FF-50E6-9FF9-6AC8
    ClockEndpoint(const svc::IClockView& view, svc::ITimeSink& sink,
                  const core::IMonotonicClock& time,
                  const ICommandGate& gate) noexcept
        : view_(view), sink_(sink), time_(time), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse report() const;
    [[nodiscard]] boot::HttpResponse offer(std::string_view body);

    const svc::IClockView& view_;
    svc::ITimeSink& sink_;
    const core::IMonotonicClock& time_;
    const ICommandGate& gate_;
};

}  // namespace api
