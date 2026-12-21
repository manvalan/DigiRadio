// uses-cert: stamp-file GOLD F159-BB8C-84B9-D8BC
/// @file
/// The FM tuner.

#include "radio/fm_tuner.hpp"

#include <array>

#include "radio/tuner_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 7D6E-9FB8-8008-17A3
FmTuner::FmTuner(SiTransport& transport,
                 const IBootStatus& boot,
                 StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Fm)
{
}

// uses-cert: stamp GOLD E791-BA60-662F-DF24
RadioStatus FmTuner::tune(const FmFrequency& frequency)
{
    signal_.reset();
    return link_.requireBand()
        .and_then([&] { return startTune(frequency); })
        .and_then([&] { return measure(StcAck::Clear); });
}

// uses-cert: stamp GOLD 9A14-B817-2CCF-511F
RadioStatus FmTuner::refresh()
{
    signal_.reset();
    return link_.requireBand().and_then([&] {
        return measure(StcAck::Keep);
    });
}

// uses-cert: stamp GOLD D4A9-B9F5-D806-649D
std::optional<FmSignal> FmTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD 33C1-B815-4D1B-8A6C
RadioStatus FmTuner::startTune(const FmFrequency& frequency)
{
    return link_.send(fmRsqStatus(StcAck::Clear))
        .and_then([&] { return link_.send(fmTuneFreq(frequency)); })
        .and_then([&] { return link_.waitStc(kFmStcTimeoutMs); });
}

// uses-cert: stamp GOLD 57F7-1D2A-FFA9-5213
RadioStatus FmTuner::measure(StcAck ack)
{
    std::array<std::uint8_t, kFmRsqReplyBytes> buffer{};
    return link_.query(fmRsqStatus(ack), buffer)
        .and_then(parseFmRsq)
        .transform([&](const FmSignal& read) { signal_ = read; });
}

}  // namespace radio
