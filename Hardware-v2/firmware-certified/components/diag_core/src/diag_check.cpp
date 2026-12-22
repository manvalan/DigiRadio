// uses-cert: stamp-file GOLD 2766-A337-6A36-02EF
/// @file
/// Construction of a check reading.

#include "diag/diag_check.hpp"

#include <algorithm>

namespace diag {

/// The array starts all NUL and its last byte is never written.
// uses-cert: stamp GOLD D82A-173E-DB2D-3F0A
Reading makeReading(Outcome outcome, std::string_view detail,
                    std::optional<std::uint32_t> takenAtMs) noexcept
{
    Reading reading{.outcome = outcome, .takenAtMs = takenAtMs};
    detail.copy(reading.detail.data(),
                std::min(detail.size(), kDetailSize - 1));
    return reading;
}

}  // namespace diag
