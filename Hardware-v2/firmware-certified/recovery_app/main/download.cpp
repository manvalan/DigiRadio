// uses-cert: stamp-file GOLD 816D-616C-8E5B-A287
/// @file
/// Download of an image over HTTPS into the other slot. Linked but not
/// reachable in R.00: the order, the resume and the checks of the image
/// come with R.2 and R.3.

#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"

/// Writes the image at the address into the slot that is not running. The
/// server is verified against the certificate bundle. C linkage: the build
/// names this symbol to the linker.
// uses-cert: stamp GOLD 4075-5C3A-0A1B-0455
extern "C" esp_err_t recoveryDownload(const char* url)
{
    esp_http_client_config_t http{};
    http.url = url;
    http.crt_bundle_attach = esp_crt_bundle_attach;
    esp_https_ota_config_t config{};
    config.http_config = &http;
    config.partial_http_download = true;
    return esp_https_ota(&config);
}
