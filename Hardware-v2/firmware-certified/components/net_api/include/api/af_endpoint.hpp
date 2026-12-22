// uses-cert: stamp-file GOLD 22EB-9745-F4C1-21AD
/// @file
/// The endpoint of service following.
#pragma once

#include <string>

#include "api/af_follow.hpp"
#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET /api/tuner/af answers settings and counters and changes nothing;
/// POST stores a change and answers the same. Neither uses the radio.
// uses-cert: stamp GOLD 54EF-7DF7-E27B-2D6F
class AfFollowEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD F061-E71F-893E-719E
    AfFollowEndpoint(IAfFollow& follow, const ICommandGate& gate) noexcept
        : follow_(follow), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse read(
        const boot::HttpRequest& request) const;
    [[nodiscard]] boot::HttpResponse write(const boot::HttpRequest& request);
    [[nodiscard]] boot::HttpResponse answer() const;

    IAfFollow& follow_;
    const ICommandGate& gate_;
};

}  // namespace api
