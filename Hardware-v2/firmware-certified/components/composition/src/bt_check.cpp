// uses-cert: stamp-file GOLD E9E4-7294-4829-7B60
/// @file
/// The diag check of the Bluetooth module.

#include "composition/bt_check.hpp"

#include <cstdint>

#include "composition/composition_constants.hpp"

namespace composition {

namespace {

/// Whether the module told an I2S rate that is not the one of the DSP.
// uses-cert: stamp GOLD 0242-C095-9BA3-4469
bool hasRateMismatch(const boot::BtStatusCell& status)
{
    const auto rate = status.stream().format.i2s;
    return rate && *rate != boot::SampleRate{kBtI2sRateHz};
}

}  // namespace

// uses-cert: stamp GOLD 5FD1-4410-621C-4EC2
BtCheck::BtCheck(const boot::BtStatusCell& status,
                 const core::IMonotonicClock& clock) noexcept
    : status_(status), clock_(clock)
{
}

// uses-cert: stamp GOLD AC8B-9D28-E269-22E2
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
