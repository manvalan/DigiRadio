// uses-cert: stamp-file GOLD D6B7-51BD-2DCA-5C78
/// @file
/// The alternate frequency and signal routes of the tuner.
#pragma once

#include "api/af_follow.hpp"
#include "api/command_gate.hpp"
#include "api/signal_meter.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET and POST /api/tuner/af. A POST answers the counters after it.
// uses-cert: stamp GOLD 0E34-90D9-43C5-4814
class AfFollowEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD E70A-2B83-1870-003E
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
// uses-cert: stamp GOLD A3AD-FB33-5444-8204
class SignalEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD DF99-D588-665F-72BC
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
