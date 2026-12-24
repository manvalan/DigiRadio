// uses-cert: stamp-file GOLD BF0C-CBE7-91D1-64CF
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
// uses-cert: stamp GOLD B566-2A5D-4604-6C0E
class LegacyRecoveryAnswer final : public boot::IEndpoint {
public:
    /// Wraps the recovery, which must outlive this endpoint.
    // uses-cert: stamp GOLD CDBD-95DD-DAEF-C899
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
