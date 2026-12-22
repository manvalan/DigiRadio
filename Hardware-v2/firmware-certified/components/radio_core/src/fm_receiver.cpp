// uses-cert: stamp-file GOLD 8B91-06AF-F4A8-1EB1
/// @file
/// The FM receiver.

#include "radio/fm_receiver.hpp"

namespace radio {

// uses-cert: stamp GOLD BD24-159C-F326-5631
FmReceiver::FmReceiver(SiTransport& transport,
                       const IBootStatus& boot,
                       StcWaiter& stc,
                       const core::IMonotonicClock& clock) noexcept
    : tuner_(transport, boot, stc), rds_(transport, boot, stc),
      clock_(clock)
{
}

// uses-cert: stamp GOLD EE60-433D-5051-92AD
RadioStatus FmReceiver::tune(const FmFrequency& frequency,
                             AntennaCapacitor capacitor)
{
    forgetProgramme();
    return tuner_.tune(frequency, capacitor);
}

// uses-cert: stamp GOLD 20C8-CF0C-9D5A-3ED8
RadioStatus FmReceiver::refresh()
{
    return tuner_.refresh();
}

// uses-cert: stamp GOLD 41E4-5982-0EA7-79F9
RadioStatus FmReceiver::pollRds()
{
    return rds_.poll(clock_.now());
}

// uses-cert: stamp GOLD 49A5-49A7-5009-71F5
std::optional<FmSignal> FmReceiver::signal() const noexcept
{
    return tuner_.signal();
}

// uses-cert: stamp GOLD 6790-216E-02F5-C465
RdsSnapshot FmReceiver::programme() const noexcept
{
    return rds_.snapshot();
}

// uses-cert: stamp GOLD F2DE-E45D-0985-51FC
RdsStats FmReceiver::reception() const noexcept
{
    return rds_.stats();
}

// uses-cert: stamp GOLD 4AA4-EE00-A91F-F6D2
void FmReceiver::forgetProgramme() noexcept
{
    rds_.reset();
}

}  // namespace radio
