// uses-cert: stamp-file GOLD D1B8-47AA-7F12-07EE
/// @file
/// The FM receiver.

#include "radio/fm_receiver.hpp"

namespace radio {

// uses-cert: stamp GOLD AFBB-123D-65D2-BBCE
FmReceiver::FmReceiver(SiTransport& transport,
                       const IBootStatus& boot,
                       StcWaiter& stc,
                       const core::IMonotonicClock& clock) noexcept
    : tuner_(transport, boot, stc), rds_(transport, boot, stc),
      clock_(clock)
{
}

// uses-cert: stamp GOLD 3723-1ED8-DAA7-D6D1
RadioStatus FmReceiver::tune(const FmFrequency& frequency,
                             AntennaCapacitor capacitor)
{
    forgetProgramme();
    return tuner_.tune(frequency, capacitor);
}

// uses-cert: stamp GOLD 5329-5D2F-A741-E6FB
RadioStatus FmReceiver::refresh()
{
    return tuner_.refresh();
}

// uses-cert: stamp GOLD 09FD-4863-DD01-94C5
RadioStatus FmReceiver::pollRds()
{
    return rds_.poll(clock_.now());
}

// uses-cert: stamp GOLD 880A-7FD7-B505-9706
RdsPresence FmReceiver::presence() const
{
    return rds_.snapshot().sync == RdsSync::Locked ? RdsPresence::Synced
                                                   : RdsPresence::None;
}

// uses-cert: stamp GOLD 9FF7-677C-7E3D-D0D3
std::optional<RdsProgramId> FmReceiver::programId() const
{
    return rds_.snapshot().station.programId;
}

// uses-cert: stamp GOLD 3BEA-B90B-1414-2E88
std::optional<StationText> FmReceiver::name() const
{
    return rds_.snapshot().name.transform([](const PsName& heard) {
        return StationText::fitted(heard.view());
    });
}

// uses-cert: stamp GOLD 126E-ABFE-DEA3-B3DD
std::optional<FmSignal> FmReceiver::signal() const noexcept
{
    return tuner_.signal();
}

// uses-cert: stamp GOLD 559C-EF3F-F2E7-6286
RdsSnapshot FmReceiver::programme() const noexcept
{
    return rds_.snapshot();
}

// uses-cert: stamp GOLD F13F-E64B-5717-528F
RdsStats FmReceiver::reception() const noexcept
{
    return rds_.stats();
}

// uses-cert: stamp GOLD B981-FEF7-A973-F63F
void FmReceiver::forgetProgramme() noexcept
{
    rds_.reset();
}

}  // namespace radio
