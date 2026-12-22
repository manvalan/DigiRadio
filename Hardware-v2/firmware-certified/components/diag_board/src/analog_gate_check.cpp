// uses-cert: stamp-file GOLD 2F09-6843-BDC0-BD9C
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

// uses-cert: stamp GOLD 1996-F294-93D1-EA7A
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

// uses-cert: stamp GOLD 428E-97BF-C9C6-AC1D
Reading AnalogGateCheck::read() const
{
    return cell_.read();
}

}  // namespace diag
