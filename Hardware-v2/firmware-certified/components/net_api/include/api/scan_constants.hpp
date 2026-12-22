// uses-cert: stamp-file GOLD D8A3-1130-638F-5258
/// @file
/// Limits of the scan requests, taken from the legacy firmware and from the
/// element of the scan.
#pragma once

#include <cstddef>
#include <cstdint>

namespace api {

/// Most steps of an FM station search when the request states none.
constexpr std::uint8_t kDefaultFmScanSteps = 45;

/// Most steps of a DAB station search when the request states none.
constexpr std::uint8_t kDefaultDabScanSteps = 38;

/// Fewest steps a request may ask for.
constexpr std::uint8_t kMinScanSteps = 1;

/// Most steps a request may ask for.
constexpr std::uint8_t kMaxScanSteps = 255;

/// Longest station name filter, in bytes of UTF-8.
constexpr std::size_t kMaxScanNameBytes = 48;

}  // namespace api
