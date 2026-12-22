// uses-cert: stamp-file GOLD F65E-197A-D27D-CC53
/// @file
/// The answer of a DSP operation that failed.
#include "api/dsp_answers.hpp"

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

// uses-cert: stamp GOLD DF22-E786-AA36-7486
boot::HttpResponse dspFailureResponse(PortFailure failure)
{
    if (failure == PortFailure::Rejected) {
        return {boot::HttpStatus::InternalError,
                errorAnswer(tokens::kDspFailed)};
    }
    return portFailureResponse(PortDomain::Audio, failure);
}

}  // namespace api
