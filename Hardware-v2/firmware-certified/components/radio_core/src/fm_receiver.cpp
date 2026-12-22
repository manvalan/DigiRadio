// uses-cert: stamp-file GOLD 0513-6E9A-EA43-03BE
/// @file
/// The FM receiver.

#include "radio/fm_receiver.hpp"

namespace radio {

// uses-cert: stamp GOLD 9F8D-5968-2496-69DE
FmReceiver::FmReceiver(SiTransport& transport,
                       const IBootStatus& boot,
                       StcWaiter& stc,
                       const core::IMonotonicClock& clock) noexcept
    : tuner_(transport, boot, stc), rds_(transport, boot, stc),
      clock_(clock)
{
}

// uses-cert: stamp GOLD 3258-94A5-0170-D46D
RadioStatus FmReceiver::tune(const FmFrequency& frequency,
                             AntennaCapacitor capacitor)
{
    forgetProgramme();
    return tuner_.tune(frequency, capacitor);
}

// uses-cert: stamp GOLD 2700-C9A2-5F87-9902
RadioStatus FmReceiver::refresh()
{
    return refreshSignal().and_then(
        [this] { return rds_.poll(clock_.now()); });
}

// uses-cert: stamp GOLD 4954-9C90-1C38-3CEB
RadioStatus FmReceiver::refreshSignal()
{
    return tuner_.refresh();
}

// uses-cert: stamp GOLD EB65-CBB6-7455-C14F
std::optional<FmSignal> FmReceiver::signal() const noexcept
{
    return tuner_.signal();
}

// uses-cert: stamp GOLD 593B-8AD1-51EF-ABA9
RdsSnapshot FmReceiver::programme() const noexcept
{
    return rds_.snapshot();
}

// uses-cert: stamp GOLD DF36-0084-3569-D4FE
RdsStats FmReceiver::reception() const noexcept
{
    return rds_.stats();
}

// uses-cert: stamp GOLD 569B-FD5B-3B73-DB12
void FmReceiver::forgetProgramme() noexcept
{
    rds_.reset();
}

}  // namespace radio
