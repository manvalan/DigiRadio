// uses-cert: stamp-file GOLD DF2D-45A6-523A-3126
/// @file
/// The outcome of an ESP-IDF call as a platform status. Target only.
#pragma once

#include <expected>

#include "esp_err.h"

#include "platform/platform_error.hpp"

namespace storage_shell {

/// Driver for anything but ESP_OK.
// uses-cert: stamp GOLD CB90-F8F5-1A07-A231
[[nodiscard]] inline platform::PlatformStatus idfStatus(
    esp_err_t error) noexcept
{
    if (error != ESP_OK) {
        return std::unexpected{platform::PlatformError::Driver};
    }
    return {};
}

}  // namespace storage_shell
