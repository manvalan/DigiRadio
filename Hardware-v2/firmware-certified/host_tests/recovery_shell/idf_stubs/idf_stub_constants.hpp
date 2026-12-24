// uses-cert: stamp-file GOLD 8FD0-2625-09F1-C45D
/// @file
/// Values of the ESP-IDF stand-ins.
#pragma once

#include <cstddef>

namespace idf_stub {

/// ESP_PARTITION_SUBTYPE_APP_OTA_0; OTA_1 follows it.
inline constexpr int kOta0Subtype = 0x10;

/// Room of a partition label, the ending zero included.
inline constexpr std::size_t kLabelBytes = 17;

}  // namespace idf_stub
