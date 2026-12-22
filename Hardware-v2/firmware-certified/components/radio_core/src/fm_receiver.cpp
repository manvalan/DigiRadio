// uses-cert: stamp-file GOLD 47C2-E74E-00F9-1A82
/// @file
/// The FM receiver.

#include "radio/fm_receiver.hpp"

namespace radio {

// uses-cert: stamp GOLD 8472-FEFF-43B8-B8E7
FmReceiver::FmReceiver(SiTransport& transport,
                       const IBootStatus& boot,
                       StcWaiter& stc,
                       const core::IMonotonicClock& clock) noexcept
    : tuner_(transport, boot, stc), rds_(transport, boot, stc),
      clock_(clock)
{
}

// uses-cert: stamp GOLD 0B42-86DD-462B-ABC2
RadioStatus FmReceiver::tune(const FmFrequency& frequency,
                             AntennaCapacitor capacitor)
{
    forgetProgramme();
    return tuner_.tune(frequency, capacitor);
}

// uses-cert: stamp GOLD F5CE-BC59-E496-59AC
RadioStatus FmReceiver::refresh()
{
    return tuner_.refresh();
}

// uses-cert: stamp GOLD 6F82-899C-BA5E-48B8
std::optional<FmSignal> FmReceiver::signal() const noexcept
{
    return tuner_.signal();
}

// uses-cert: stamp GOLD EF09-7107-DBE5-9452
RdsSnapshot FmReceiver::programme() const noexcept
{
    return rds_.snapshot();
}

// uses-cert: stamp GOLD 1CDD-ABA9-D6D1-C63D
void FmReceiver::forgetProgramme() noexcept
{
    rds_.reset();
}

}  // namespace radio
