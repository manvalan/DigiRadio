// uses-cert: stamp-file GOLD F0FC-F013-DE3B-505C
/// @file
/// The recovery answered as the legacy firmware did.

#include "api/legacy_recovery_answer.hpp"

#include <utility>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// The answer of the recovery in the legacy form.
// uses-cert: stamp GOLD F73D-7353-3D44-4ECF
boot::HttpResponse legacyFormOf(boot::HttpResponse recovered)
{
    if (recovered.status == boot::HttpStatus::Ok) {
        return okResponse(statusAnswer(tokens::kRestartingIntoSafe));
    }
    if (recovered.status == boot::HttpStatus::Conflict) {
        recovered.body = legacyErrorAnswer(tokens::kNoSafeImageInOtherSlot);
    }
    return recovered;
}

}  // namespace

// uses-cert: stamp GOLD 5117-09AE-10E3-D60D
boot::HttpResponse LegacyRecoveryAnswer::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Post,
                      commands::CommandId::SafeRestart};
    if (auto refusal = refusalOf(request, route, gate_)) {
        return std::move(*refusal);
    }
    return legacyFormOf(recovery_.handle(request));
}

}  // namespace api
