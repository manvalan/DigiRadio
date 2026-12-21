// uses-cert: stamp-file GOLD 652A-23A5-F73A-C4C1
/// @file
/// Values of the pin probe: line levels, request parsing and the HTTP
/// answers. This file holds values only, so that every number has one name.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace platform {

/// Level of a probed line driven low.
constexpr std::uint8_t kProbeLevelLow = 0;
/// Level of a probed line driven high.
constexpr std::uint8_t kProbeLevelHigh = 1;

/// Time one probe may last, both ends included.
// uses-cert: stamp GOLD 3588-D4DF-DDFC-06A2
struct ProbeDurationRange {
    /// Shortest probe.
    static constexpr core::Delay<core::s> kMin{1};
    /// Longest probe.
    static constexpr core::Delay<core::s> kMax{300};
};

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
