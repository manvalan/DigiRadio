// uses-cert: stamp-file GOLD D628-1FA3-B9F7-135D
/// @file
/// The outcome of an ESP-IDF call as a platform status. Target only.
#pragma once

#include <expected>

#include "esp_err.h"

#include "platform/platform_error.hpp"

namespace storage_shell {

/// Driver for anything but ESP_OK.
// uses-cert: stamp GOLD 5730-D8A2-4A9B-25E9
[[nodiscard]] inline platform::PlatformStatus idfStatus(
    esp_err_t error) noexcept
{
    if (error != ESP_OK) {
        return std::unexpected{platform::PlatformError::Driver};
    }
    return {};
}

}  // namespace storage_shell
