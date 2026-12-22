// uses-cert: stamp-file GOLD 31EF-6441-F21C-78C8
/// @file
/// The answer of a DSP operation that failed.
#pragma once

#include "api/port_failure.hpp"
#include "boot/http_types.hpp"

namespace api {

/// 500 dsp_failed, as the legacy firmware, when the DSP refused; every
/// other failure has its row of the audio family.
[[nodiscard]] boot::HttpResponse dspFailureResponse(PortFailure failure);

}  // namespace api
