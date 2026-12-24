// uses-cert: stamp-file GOLD A00F-C3A2-EBF6-C2FB
/// @file
/// Values of the tests of the U3 addresses, commands and limits. This file
/// holds values only.
#pragma once

#include <cstdint>

namespace storage_test {

/// An address on a sector boundary.
inline constexpr std::int64_t kSectorStart = 8192;
/// An address on a page boundary that is not on a sector boundary.
inline constexpr std::int64_t kPageStart = 8448;
/// An address on no boundary.
inline constexpr std::int64_t kOddAddress = 8449;
/// The last byte of U3.
inline constexpr std::int64_t kLastByte = 16777215;
/// The first byte past U3.
inline constexpr std::int64_t kPastEnd = 16777216;
/// The size of the Si4684 image store, about 1.05 MB.
inline constexpr std::int64_t kSi4684Bytes = 1101824;
/// A content that declares more than that.
inline constexpr std::int64_t kLargerBytes = 1101825;
/// More than the whole of U3.
inline constexpr std::int64_t kBeyondU3Bytes = 16777217;

}  // namespace storage_test
