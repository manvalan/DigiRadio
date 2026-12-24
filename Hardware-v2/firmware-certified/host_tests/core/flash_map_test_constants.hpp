// uses-cert: stamp-file GOLD 1265-3FDC-44ED-1538
/// @file
/// Values used only by the tests of the flash map.
#pragma once

#include <cstddef>

namespace core_test {

/// Columns of a row of partitions.csv: Name, Type, SubType, Offset, Size.
constexpr std::size_t kNameColumn = 0;
constexpr std::size_t kOffsetColumn = 3;
constexpr std::size_t kSizeColumn = 4;

}  // namespace core_test
