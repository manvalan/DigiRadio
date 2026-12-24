// uses-cert: stamp-file GOLD 6FC1-B805-E975-9520
/// @file
/// The alternate frequency and signal routes of the tuner.
#pragma once

#include "api/af_follow.hpp"
#include "api/command_gate.hpp"
#include "api/signal_meter.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET and POST /api/tuner/af. A POST answers the counters after it.
// uses-cert: stamp GOLD DCE0-4DCC-AA8C-2916
class AfFollowEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD CE56-B628-892B-9957
    AfFollowEndpoint(IAfFollow& port, const ICommandGate& gate) noexcept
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
    [[nodiscard]] boot::HttpResponse statsAnswer() const;

    IAfFollow& port_;
    const ICommandGate& gate_;
};

/// GET /api/tuner/signal.
// uses-cert: stamp GOLD 0759-0BF1-773C-13E2
class SignalEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD B458-2F2C-D152-472A
    SignalEndpoint(const ISignalMeter& port,
                   const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const ISignalMeter& port_;
    const ICommandGate& gate_;
};

}  // namespace api
