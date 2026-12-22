// uses-cert: stamp-file GOLD 6C82-61E3-E966-8C89
/// @file
/// The FM receiver.

#include "radio/fm_receiver.hpp"

namespace radio {

// uses-cert: stamp GOLD 8067-8AFF-4C27-357B
FmReceiver::FmReceiver(SiTransport& transport,
                       const IBootStatus& boot,
                       StcWaiter& stc,
                       const core::IMonotonicClock& clock) noexcept
    : tuner_(transport, boot, stc), rds_(transport, boot, stc),
      clock_(clock)
{
}

// uses-cert: stamp GOLD 46B0-C4C4-A51D-ECE7
RadioStatus FmReceiver::tune(const FmFrequency& frequency,
                             AntennaCapacitor capacitor)
{
    forgetProgramme();
    return tuner_.tune(frequency, capacitor);
}

// uses-cert: stamp GOLD EFA8-6E04-F015-B518
RadioStatus FmReceiver::refresh()
{
    return refreshSignal().and_then(
        [this] { return rds_.poll(clock_.now()); });
}

// uses-cert: stamp GOLD 9639-12CD-B014-5772
RadioStatus FmReceiver::refreshSignal()
{
    return tuner_.refresh();
}

// uses-cert: stamp GOLD 455B-C5AE-7617-2AA1
std::optional<FmSignal> FmReceiver::signal() const noexcept
{
    return tuner_.signal();
}

// uses-cert: stamp GOLD B769-3377-701F-D5A4
RdsSnapshot FmReceiver::programme() const noexcept
{
    return rds_.snapshot();
}

// uses-cert: stamp GOLD BF7C-3AA1-EF6A-CFE5
void FmReceiver::forgetProgramme() noexcept
{
    rds_.reset();
}

}  // namespace radio
