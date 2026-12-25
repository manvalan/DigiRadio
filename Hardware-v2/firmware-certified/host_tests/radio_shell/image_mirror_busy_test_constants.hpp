// uses-cert: stamp-file GOLD 7367-BCC5-F003-90FF
/// @file
/// Values of the tests of the mirror under the busy flash. Values only.
#pragma once

#include <cstdint>

namespace storage_test_room {

/// Bytes of the fake volume, far more than the image needs twice.
inline constexpr std::int64_t kBytes = 16777216;

}  // namespace storage_test_room
