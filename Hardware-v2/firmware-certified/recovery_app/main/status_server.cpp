// uses-cert: stamp-file GOLD 88B1-92B4-C014-63D7
/// @file
/// HTTP server of the recovery image.

#include "status_server.hpp"

#include "esp_http_server.h"
#include "recovery_constants.hpp"

namespace recovery_app {

namespace {

/// Answers GET /api/safe/status with the fixed body.
// uses-cert: stamp GOLD C865-0DB2-0020-98E9
esp_err_t answerStatus(httpd_req_t* request)
{
    const esp_err_t typed = httpd_resp_set_type(request, "application/json");
    if (typed != ESP_OK) {
        return typed;
    }
    return httpd_resp_sendstr(request, kStatusBody);
}

}  // namespace

// uses-cert: stamp GOLD 4282-8956-6144-0F8E
BootResult startStatusServer()
{
    const httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = nullptr;
    const httpd_uri_t status{.uri = kStatusPath,
                             .method = HTTP_GET,
                             .handler = answerStatus,
                             .user_ctx = nullptr};
    return stepOf(httpd_start(&server, &config), BootError::Server)
        .and_then([&server, &status] {
            return stepOf(httpd_register_uri_handler(server, &status),
                          BootError::Server);
        });
}

}  // namespace recovery_app
