// uses-cert: stamp-file GOLD 0573-0785-7570-C080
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
