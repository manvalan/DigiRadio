// uses-cert: stamp-file GOLD CF97-93F9-EA8B-0D6F
/// @file
/// Construction of a check reading.

#include "diag/diag_check.hpp"

#include <algorithm>

namespace diag {

/// The array starts all NUL and its last byte is never written.
// uses-cert: stamp GOLD 51E1-3E61-2FB6-CB10
Reading makeReading(Outcome outcome, std::string_view detail,
                    std::optional<std::uint32_t> takenAtMs) noexcept
{
    Reading reading{.outcome = outcome, .takenAtMs = takenAtMs};
    detail.copy(reading.detail.data(),
                std::min(detail.size(), kDetailSize - 1));
    return reading;
}

}  // namespace diag
