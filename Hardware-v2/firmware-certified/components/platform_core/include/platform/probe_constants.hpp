// uses-cert: stamp-file GOLD 0C11-8182-EB5A-B7AB
/// @file
/// Values of the pin probe: line levels, request parsing and the HTTP
/// answers. This file holds values only, so that every number has one name.
#pragma once

#include <cstddef>
#include <cstdint>

namespace platform {

/// Level of a probed line driven low.
constexpr std::uint8_t kProbeLevelLow = 0;
/// Level of a probed line driven high.
constexpr std::uint8_t kProbeLevelHigh = 1;

/// Milliseconds in one second.
constexpr std::uint32_t kMillisPerSecond = 1000;

/// Base of the numbers a probe request carries.
constexpr int kDecimalBase = 10;
/// Most digits one number of a probe request may have.
constexpr std::size_t kProbeMaxDigits = 3;

/// HTTP status of an accepted probe request.
constexpr int kHttpOk = 200;
/// HTTP status of a request with a refused value.
constexpr int kHttpBadRequest = 400;
/// HTTP status of a request the board state forbids: a pin is held, or the
/// domain of the pin has no power.
constexpr int kHttpConflict = 409;
/// HTTP status of a request the board failed to carry out.
constexpr int kHttpServerError = 500;

}  // namespace platform
