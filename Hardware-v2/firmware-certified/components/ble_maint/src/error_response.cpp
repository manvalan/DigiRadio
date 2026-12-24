// uses-cert: stamp-file GOLD 0B0C-235A-E4CF-CFFF
/// @file
/// Error answer: a status and a code.

#include "ble_maint/error_response.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 7783-EE0D-0460-4AA4
boot::HttpResponse errorResponse(boot::HttpStatus status,
                                 std::string_view code)
{
    boot::JsonObjectBuilder json;
    json.addText(boot::kJsonErrorField, code);
    return boot::HttpResponse{status, json.str()};
}

}  // namespace ble_maint
