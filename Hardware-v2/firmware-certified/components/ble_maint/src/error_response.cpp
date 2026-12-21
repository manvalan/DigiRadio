// uses-cert: stamp-file GOLD 8A86-989E-F6B5-E4EE
/// @file
/// Error answer: a status and a code.

#include "ble_maint/error_response.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 8049-7042-C576-B3A7
boot::HttpResponse errorResponse(boot::HttpStatus status,
                                 std::string_view code)
{
    boot::JsonObjectBuilder json;
    json.addText(boot::kJsonErrorField, code);
    return boot::HttpResponse{status, json.str()};
}

}  // namespace ble_maint
