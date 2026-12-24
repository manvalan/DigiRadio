// uses-cert: stamp-file GOLD 6DD8-F41E-C5C8-8C9A
/// @file
/// The error answer of the endpoints of the maintenance link.
#pragma once

#include <string_view>

#include "boot/http_types.hpp"

namespace ble_maint {

/// An answer with the status and a body of one member, the error code. The
/// body never holds anything the client sent.
[[nodiscard]] boot::HttpResponse errorResponse(boot::HttpStatus status,
                                               std::string_view code);

}  // namespace ble_maint
