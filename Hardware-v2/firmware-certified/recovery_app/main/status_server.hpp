// uses-cert: stamp-file GOLD 007D-58FE-B6BF-6BB7
/// @file
/// HTTP server of the recovery image.
#pragma once

#include "boot_error.hpp"

namespace recovery_app {

/// Serves the read-only status route. Every other path answers 404, also
/// GET /api/system/version: that is how the page tells a recovery apart.
BootResult startStatusServer();

}  // namespace recovery_app
