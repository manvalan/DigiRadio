// uses-cert: stamp-file GOLD C6A0-2E94-072E-C399
/// @file
/// The FM receiver.

#include "radio/fm_receiver.hpp"

namespace radio {

// uses-cert: stamp GOLD D1ED-E4A6-28B3-ACD3
FmReceiver::FmReceiver(SiTransport& transport,
                       const IBootStatus& boot,
                       StcWaiter& stc,
                       const core::IMonotonicClock& clock) noexcept
    : tuner_(transport, boot, stc), rds_(transport, boot, stc),
      clock_(clock)
{
}

// uses-cert: stamp GOLD 8B5C-3B37-C2D0-B8F9
RadioStatus FmReceiver::tune(const FmFrequency& frequency,
                             AntennaCapacitor capacitor)
{
    forgetProgramme();
    return tuner_.tune(frequency, capacitor);
}

// uses-cert: stamp GOLD 0D0C-2443-A207-0A6A
RadioStatus FmReceiver::refresh()
{
    return tuner_.refresh();
}

// uses-cert: stamp GOLD A798-6C63-8545-3E48
RadioStatus FmReceiver::pollRds()
{
    return rds_.poll(clock_.now());
}

// uses-cert: stamp GOLD CC1F-8065-2572-7C2B
RdsPresence FmReceiver::presence() const
{
    return rds_.snapshot().sync == RdsSync::Locked ? RdsPresence::Synced
                                                   : RdsPresence::None;
}

// uses-cert: stamp GOLD 1F79-E241-6BF1-AFB9
std::optional<RdsProgramId> FmReceiver::programId() const
{
    return rds_.snapshot().station.programId;
}

// uses-cert: stamp GOLD C30B-36BF-1AE0-ADC2
std::optional<StationText> FmReceiver::name() const
{
    return rds_.snapshot().name.transform([](const PsName& heard) {
        return StationText::fitted(heard.view());
    });
}

// uses-cert: stamp GOLD 4406-A88D-9146-8E37
std::optional<FmSignal> FmReceiver::signal() const noexcept
{
    return tuner_.signal();
}

// uses-cert: stamp GOLD 9E80-0358-3B82-3E2B
RdsSnapshot FmReceiver::programme() const noexcept
{
    return rds_.snapshot();
}

// uses-cert: stamp GOLD 97A3-FE70-3BA7-CE79
RdsStats FmReceiver::reception() const noexcept
{
    return rds_.stats();
}

// uses-cert: stamp GOLD 574A-A29F-DE9F-8E62
void FmReceiver::forgetProgramme() noexcept
{
    rds_.reset();
}

}  // namespace radio
