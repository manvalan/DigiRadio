// uses-cert: stamp-file GOLD A835-1372-039F-D9FD
/// @file
/// The diag check of the Bluetooth module.

#include "composition/bt_check.hpp"

#include <cstdint>

#include "composition/composition_constants.hpp"

namespace composition {

namespace {

/// Whether the module told an I2S rate that is not the one of the DSP.
// uses-cert: stamp GOLD 7F6E-08FE-2F87-7152
bool hasRateMismatch(const boot::BtStatusCell& status)
{
    const auto rate = status.stream().format.i2s;
    return rate && *rate != boot::SampleRate{kBtI2sRateHz};
}

}  // namespace

// uses-cert: stamp GOLD B37D-63FD-7330-E145
BtCheck::BtCheck(const boot::BtStatusCell& status,
                 const core::IMonotonicClock& clock) noexcept
    : status_(status), clock_(clock)
{
}

// uses-cert: stamp GOLD 06D9-CFAE-268F-479C
diag::Reading BtCheck::read() const
{
    const boot::BtStatus verdict = status_.verdict();
    const auto takenAt = static_cast<std::uint32_t>(
        clock_.now().fromOrigin().value());
    if (verdict == boot::BtStatus::Ready && hasRateMismatch(status_)) {
        return diag::makeReading(diag::Outcome::Failed, kBtRateMismatchDetail,
                                 takenAt);
    }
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
