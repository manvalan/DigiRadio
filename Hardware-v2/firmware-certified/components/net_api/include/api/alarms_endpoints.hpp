// uses-cert: stamp-file GOLD CF54-BB98-5E18-689C
/// @file
/// GET and PUT /api/alarms of the release that has no alarms yet: the app
/// reads an empty table, so that it goes on to the sleep timer.
#pragma once

#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"
#include "core/monotonic_clock.hpp"
#include "svc/clock_view.hpp"

namespace api {

/// GET: {"time_valid":…,"local_time":"YYYY-MM-DDTHH:MM","alarms":[]}, with
/// an empty local_time while the time is unknown.
// uses-cert: stamp GOLD 814B-35DF-8D92-46FE
class AlarmsPlaceholderEndpoint final : public boot::IEndpoint {
public:
    /// Reads the view at the monotonic clock; all must outlive it.
    // uses-cert: stamp GOLD 92D8-E49C-7A57-B468
    AlarmsPlaceholderEndpoint(const svc::IClockView& clock,
                              const core::IMonotonicClock& time,
                              const ICommandGate& gate) noexcept
        : clock_(clock), time_(time), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const svc::IClockView& clock_;
    const core::IMonotonicClock& time_;
    const ICommandGate& gate_;
};

/// PUT: always 503 {"error":"not_available"}; the body is ignored and
/// nothing is stored.
// uses-cert: stamp GOLD 3A4C-66D6-D97D-DB20
class AlarmsRefusalEndpoint final : public boot::IEndpoint {
public:
    /// The gate must outlive the endpoint.
    // uses-cert: stamp GOLD 028B-AE82-D4DC-058C
    explicit AlarmsRefusalEndpoint(const ICommandGate& gate) noexcept
        : gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const ICommandGate& gate_;
};

}  // namespace api
