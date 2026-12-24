// uses-cert: stamp-file GOLD 991B-13D9-F223-25F1
/// @file
/// Verdict of bootSafe().

#include "diag_board/analog_gate_check.hpp"

#include <cstddef>

#include "diag_board/diag_board_constants.hpp"

namespace diag {

static_assert(kBootSafeDetails.size() ==
                  static_cast<std::size_t>(platform::PlatformError::Denied) +
                      1,
              "kBootSafeDetails needs one word for every PlatformError");

// uses-cert: stamp GOLD BCE1-733F-85C7-DD76
void AnalogGateCheck::onBootSafe(const platform::PlatformStatus& outcome,
                                 std::uint32_t nowMs)
{
    if (outcome.has_value()) {
        cell_.publish(makeReading(Outcome::Passed, kOkDetail, nowMs));
        return;
    }
    const auto index = static_cast<std::size_t>(outcome.error());
    cell_.publish(
        makeReading(Outcome::Failed, kBootSafeDetails[index], nowMs));
}

// uses-cert: stamp GOLD A2B8-7767-62A0-E31A
Reading AnalogGateCheck::read() const
{
    return cell_.read();
}

}  // namespace diag
