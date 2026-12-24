// uses-cert: stamp-file GOLD 8042-B7C1-80D7-01DD
/// @file
/// The answer of a DSP operation that failed.
#include "api/dsp_answers.hpp"

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

// uses-cert: stamp GOLD BF3D-8FD9-EACF-4B64
boot::HttpResponse dspFailureResponse(PortFailure failure)
{
    if (failure == PortFailure::Rejected) {
        return {boot::HttpStatus::InternalError,
                errorAnswer(tokens::kDspFailed)};
    }
    return portFailureResponse(PortDomain::Audio, failure);
}

}  // namespace api
