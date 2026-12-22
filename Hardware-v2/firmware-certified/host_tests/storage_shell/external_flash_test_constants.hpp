// uses-cert: stamp-file GOLD 4FEB-290F-F03F-7BEF
/// @file
/// IDs, clocks and labels of the U3 hand-over tests. Values only.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "storage/jedec_id.hpp"

namespace storage_test {

/// The ID of the part of board 1.
inline constexpr storage::JedecId kProbed{0xC8, 0x40, 0x18};
/// Another part of the same size.
inline constexpr storage::JedecId kOther{0xEF, 0x40, 0x18};
/// Clocks tried, in hertz and in order.
inline const std::vector<std::int32_t> kClocksTried{10000000, 5000000,
                                                    1000000};
/// One character more than a label holds.
inline constexpr std::string_view kLongLabel = "seventeen_letters";
/// Bytes of a fake flash whose ID alone is read.
inline constexpr std::size_t kRawFlashBytes = 4096;

}  // namespace storage_test
