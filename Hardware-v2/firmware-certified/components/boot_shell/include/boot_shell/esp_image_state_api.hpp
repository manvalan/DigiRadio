// uses-cert: stamp-file GOLD E63D-A457-1C6A-C257
/// @file
/// Seam over the ESP-IDF call that reads the state of the running image. It
/// is kept apart from IEspOtaApi so that each seam stays within its size.
#pragma once

#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Read-only access to the confirmation state of the running image.
// uses-cert: stamp GOLD 1BC5-148C-A8F4-3918
class IEspImageStateApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspImageStateApi() = default;

    /// Image state code of the running firmware, read without any change.
    [[nodiscard]] virtual EspResult<EspCode> runningImageState() const = 0;
};

}  // namespace boot_shell
