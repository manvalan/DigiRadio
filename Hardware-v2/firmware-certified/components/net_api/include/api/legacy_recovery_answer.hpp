// uses-cert: stamp-file GOLD ECBC-09ED-CC2B-D4EA
/// @file
/// POST /api/system/safe: the recovery of the boot path under the path and
/// with the answers of the legacy firmware.
#pragma once

#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// Asks the recovery to boot the safe image and rewrites its answer: 200
/// {"status":"restarting into the safe image"}, 409 {"error":"no safe image
/// in the other slot"}. Any other failure keeps the answer of the recovery.
// uses-cert: stamp GOLD 9AF7-56E0-162D-2584
class LegacyRecoveryAnswer final : public boot::IEndpoint {
public:
    /// Wraps the recovery, which must outlive this endpoint.
    // uses-cert: stamp GOLD E396-20EA-C0E3-D0BB
    LegacyRecoveryAnswer(boot::IEndpoint& recovery,
                         const ICommandGate& gate) noexcept
        : recovery_(recovery), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    boot::IEndpoint& recovery_;
    const ICommandGate& gate_;
};

}  // namespace api
