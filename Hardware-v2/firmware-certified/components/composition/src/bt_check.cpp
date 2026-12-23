// uses-cert: stamp-file GOLD EFFA-53C4-9097-C6E8
/// @file
/// The diag check of the Bluetooth module.

#include "composition/bt_check.hpp"

#include <cstdint>

#include "composition/composition_constants.hpp"

namespace composition {

// uses-cert: stamp GOLD B37D-63FD-7330-E145
BtCheck::BtCheck(const boot::BtStatusCell& status,
                 const core::IMonotonicClock& clock) noexcept
    : status_(status), clock_(clock)
{
}

// uses-cert: stamp GOLD F7AA-90B6-EE73-84D5
diag::Reading BtCheck::read() const
{
    const boot::BtStatus verdict = status_.verdict();
    const auto takenAt = static_cast<std::uint32_t>(
        clock_.now().fromOrigin().value());
    if (verdict == boot::BtStatus::Ready) {
        return diag::makeReading(diag::Outcome::Passed, kPassedDetail,
                                 takenAt);
    }
    const diag::Outcome outcome = boot::isBtFailure(verdict)
                                      ? diag::Outcome::Failed
                                      : diag::Outcome::NotRun;
    return diag::makeReading(outcome, boot::btStatusName(verdict), takenAt);
}

}  // namespace composition
