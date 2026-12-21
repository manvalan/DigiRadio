// uses-cert: stamp-file GOLD 8DC7-B571-0F29-F188
/// @file
/// The body of GET /api/diag, as the legacy v2 firmware writes it.
#pragma once

#include <string>

#include "api/diag_views.hpp"

namespace api {

/// The report as JSON. A check passes only when it was measured good; one
/// that did not run counts as skipped, and "ok" is true only when at least
/// one check ran and none failed or was skipped. A firmware or system
/// section that could not be read is written as an empty object.
[[nodiscard]] std::string serializeDiag(const DiagReport &report);

}  // namespace api
