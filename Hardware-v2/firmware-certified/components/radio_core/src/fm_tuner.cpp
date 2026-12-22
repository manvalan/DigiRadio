// uses-cert: stamp-file GOLD 31E2-710E-033C-9E39
/// @file
/// The FM tuner.

#include "radio/fm_tuner.hpp"

#include <array>

#include "radio/tuner_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD E1CE-28AB-598C-D4BD
FmTuner::FmTuner(SiTransport& transport,
                 const IBootStatus& boot,
                 StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Fm)
{
}

// uses-cert: stamp GOLD 8D15-E896-9F1D-B613
RadioStatus FmTuner::tune(const FmFrequency& frequency,
                          AntennaCapacitor capacitor)
{
    signal_.reset();
    return link_.requireBand()
        .and_then([&] { return startTune(frequency, capacitor); })
        .and_then([&] { return measure(StcAck::Clear); });
}

// uses-cert: stamp GOLD 173F-A70E-A0D2-C778
RadioStatus FmTuner::refresh()
{
    signal_.reset();
    return link_.requireBand().and_then([&] {
        return measure(StcAck::Keep);
    });
}

// uses-cert: stamp GOLD AF2B-DC96-338B-4A4D
std::optional<FmSignal> FmTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD 04DF-7FC9-F6E0-7741
RadioStatus FmTuner::startTune(const FmFrequency& frequency,
                               AntennaCapacitor capacitor)
{
    return link_.send(fmRsqStatus(StcAck::Clear))
        .and_then([&] { return link_.send(fmTuneFreq(frequency, capacitor)); })
        .and_then([&] { return link_.waitStc(kFmStcTimeout); });
}

// uses-cert: stamp GOLD D9A9-73B0-DF42-6E2C
RadioStatus FmTuner::measure(StcAck ack)
{
    std::array<std::uint8_t, kFmRsqReplyBytes> buffer{};
    return link_.query(fmRsqStatus(ack), buffer)
        .and_then(parseFmRsq)
        .transform([&](const FmSignal& read) { signal_ = read; });
}

}  // namespace radio
