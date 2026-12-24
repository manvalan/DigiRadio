// uses-cert: stamp-file GOLD C0CB-8AB4-9121-8BDF
/// @file
/// The FM tuner.

#include "radio/fm_tuner.hpp"

#include <array>

#include "radio/tuner_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD D968-7756-51DC-18F6
FmTuner::FmTuner(SiTransport& transport,
                 const IBootStatus& boot,
                 StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Fm)
{
}

// uses-cert: stamp GOLD 0A6C-5BFA-0982-05BE
RadioStatus FmTuner::tune(const FmFrequency& frequency,
                          AntennaCapacitor capacitor)
{
    signal_.reset();
    return link_.requireBand()
        .and_then([&] { return startTune(frequency, capacitor); })
        .and_then([&] { return measure(StcAck::Clear); });
}

// uses-cert: stamp GOLD 693D-0CC9-D474-94C0
RadioStatus FmTuner::refresh()
{
    signal_.reset();
    return link_.requireBand().and_then([&] {
        return measure(StcAck::Keep);
    });
}

// uses-cert: stamp GOLD 285B-596B-0737-F519
std::optional<FmSignal> FmTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD AC00-3FC5-2F45-424C
RadioStatus FmTuner::startTune(const FmFrequency& frequency,
                               AntennaCapacitor capacitor)
{
    return link_.send(fmRsqStatus(StcAck::Clear))
        .and_then([&] { return link_.send(fmTuneFreq(frequency, capacitor)); })
        .and_then([&] { return link_.waitStc(kFmStcTimeout); });
}

// uses-cert: stamp GOLD 7CF0-FF6E-D996-7FEE
RadioStatus FmTuner::measure(StcAck ack)
{
    std::array<std::uint8_t, kFmRsqReplyBytes> buffer{};
    return link_.query(fmRsqStatus(ack), buffer)
        .and_then(parseFmRsq)
        .transform([&](const FmSignal& read) { signal_ = read; });
}

}  // namespace radio
