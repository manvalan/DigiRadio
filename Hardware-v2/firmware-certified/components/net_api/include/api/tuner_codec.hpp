// uses-cert: stamp-file GOLD CFCB-D475-60DE-835B
/// @file
/// JSON of the tuner endpoints, as the legacy firmware writes and reads it.
#pragma once

#include <string>

#include "api/tuner_views.hpp"

namespace api {

/// Body of GET /api/tuner/status and of the answer to a tune request. The
/// part of the other band, or a part that is absent, is written as null.
[[nodiscard]] std::string serializeTunerStatus(const TunerStatusView &status);

}  // namespace api
