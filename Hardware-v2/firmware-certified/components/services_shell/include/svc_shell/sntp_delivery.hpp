// uses-cert: stamp-file GOLD D12F-02E2-4DAC-5A8A
/// @file
/// Hands the seconds of the SNTP client to the listener.
#pragma once

#include <cstdint>

#include "svc_shell/sntp_api.hpp"

namespace svc_shell {

/// Gives the listener the time of that many seconds from 1970, or tells it
/// the value is invalid: before 1970 or after the last plausible instant.
void deliverSntpSeconds(std::int64_t seconds, ISntpListener& listener);

}  // namespace svc_shell
