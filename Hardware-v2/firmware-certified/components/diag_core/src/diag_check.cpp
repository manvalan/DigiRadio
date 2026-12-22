// uses-cert: stamp-file GOLD 7DC6-5E60-2D30-A0D3
/// @file
/// Construction of a check reading.

#include "diag/diag_check.hpp"

#include <algorithm>

namespace diag {

/// The array starts all NUL and its last byte is never written.
// uses-cert: stamp GOLD C2F4-50CA-B3CF-20D7
Reading makeReading(Outcome outcome, std::string_view detail) noexcept
{
    Reading reading{.outcome = outcome};
    detail.copy(reading.detail.data(),
                std::min(detail.size(), kDetailSize - 1));
    return reading;
}

}  // namespace diag
