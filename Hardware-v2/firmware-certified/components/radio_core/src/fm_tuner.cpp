// uses-cert: stamp-file GOLD CBC4-B958-D470-19D5
/// @file
/// The FM tuner.

#include "radio/fm_tuner.hpp"

#include <array>

#include "radio/tuner_constants.hpp"
#include "tuner_io.hpp"

namespace radio {

// uses-cert: stamp GOLD 6B79-9885-0671-B9D9
FmTuner::FmTuner(SiTransport& transport,
                 const IBootStatus& boot,
                 StcWaiter& stc) noexcept
    : transport_(transport), boot_(boot), stc_(stc)
{
}

// uses-cert: stamp GOLD BF0F-2A99-DF1F-C959
RadioStatus FmTuner::tune(const FmFrequency& frequency)
{
    signal_.reset();
    return requireBooted(boot_, Band::Fm)
        .and_then([&] { return startTune(frequency); })
        .and_then([&] { return measure(StcAck::Clear); });
}

// uses-cert: stamp GOLD 6DF4-BB9C-0E81-8D3F
RadioStatus FmTuner::refresh()
{
    signal_.reset();
    return requireBooted(boot_, Band::Fm).and_then([&] {
        return measure(StcAck::Keep);
    });
}

// uses-cert: stamp GOLD B37F-ACB1-F76F-BE97
std::optional<FmSignal> FmTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD EBDB-B7E4-3945-C0D7
RadioStatus FmTuner::startTune(const FmFrequency& frequency)
{
    return transport_.send(fmRsqStatus(StcAck::Clear))
        .and_then([&] { return transport_.send(fmTuneFreq(frequency)); })
        .and_then([&] { return stc_.wait(kFmStcTimeoutMs); });
}

// uses-cert: stamp GOLD 95DC-59EF-29D2-E481
RadioStatus FmTuner::measure(StcAck ack)
{
    std::array<std::uint8_t, kFmRsqReplyBytes> buffer{};
    return querySi(transport_, fmRsqStatus(ack), buffer)
        .and_then(parseFmRsq)
        .transform([&](const FmSignal& read) { signal_ = read; });
}

}  // namespace radio
