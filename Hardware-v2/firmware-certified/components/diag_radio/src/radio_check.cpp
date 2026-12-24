// uses-cert: stamp-file GOLD 9240-65FA-D67B-6F53
/// @file
/// Verdict on the radio tuner.

#include "diag_radio/radio_check.hpp"

#include "diag/reading_stamp.hpp"
#include "diag_radio/diag_radio_constants.hpp"
#include "radio/radio_error_name.hpp"

namespace diag {
namespace {

/// The verdict of a powered chip: the last failure wins over the boot; a
/// chip never asked for a band has not been tried, which is not a fault.
// uses-cert: stamp GOLD 2F0F-733D-8EC0-C0B4
Reading poweredVerdict(const radio::RadioHealth& health)
{
    if (health.lastError) {
        return makeReading(Outcome::Failed,
                           radio::radioErrorName(*health.lastError));
    }
    const radio::RadioBoot& chip = health.chip;
    if (chip.run != radio::ChipRun::Booted && !chip.band) {
        return makeReading(Outcome::NotRun, kNotRequestedDetail);
    }
    if (chip.run != radio::ChipRun::Booted || !chip.band) {
        return makeReading(Outcome::Failed, kChipNotBootedDetail);
    }
    return makeReading(Outcome::Passed, *chip.band == radio::Band::Fm
                                            ? kFmBootedDetail
                                            : kDabBootedDetail);
}

}  // namespace

// uses-cert: stamp GOLD 903B-1DE3-7AD8-7185
RadioCheck::RadioCheck(const LateRadioHealth& health,
                       const core::IMonotonicClock& clock) noexcept
    : health_(health), clock_(clock)
{
}

// uses-cert: stamp GOLD 0ABD-EABE-F487-99E1
Reading RadioCheck::read() const
{
    const auto health = health_.health();
    if (!health) {
        return makeReading(Outcome::NotRun, kRadioNotBuiltDetail);
    }
    if (health->analog == radio::AnalogSupply::Off) {
        return makeReading(Outcome::NotRun, kAnalogOffDetail);
    }
    Reading reading = poweredVerdict(*health);
    reading.takenAtMs = stampOf(clock_.now());
    return reading;
}

}  // namespace diag
