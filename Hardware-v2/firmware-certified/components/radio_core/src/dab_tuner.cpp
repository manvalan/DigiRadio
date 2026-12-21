// uses-cert: stamp-file GOLD 676C-4750-4899-2290
/// @file
/// The DAB tuner.

#include "radio/dab_tuner.hpp"

#include <array>

#include "radio/tuner_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 9013-F886-2B16-7094
DabTuner::DabTuner(SiTransport& transport,
                   const IBootStatus& boot,
                   StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Dab)
{
}

// uses-cert: stamp GOLD CCEB-2837-B3FE-69F3
RadioStatus DabTuner::setFrequencyList()
{
    return link_.requireBand().and_then([&] {
        return link_.sendBytes(dabSetFreqList());
    });
}

// uses-cert: stamp GOLD FAE5-3C6D-DACD-FC3C
RadioStatus DabTuner::tune(DabChannel channel)
{
    signal_.reset();
    return link_.requireBand()
        .and_then([&] { return startTune(channel); })
        .and_then([&] { return measure(); });
}

// uses-cert: stamp GOLD D0A1-7D96-3C8E-477F
std::optional<DabSignal> DabTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD 86AC-01D5-3026-47A7
RadioStatus DabTuner::startTune(DabChannel channel)
{
    return link_.send(dabDigradStatus(StcAck::Acknowledge))
        .and_then([&] { return link_.send(dabTuneFreq(channel)); })
        .and_then([&] { return link_.waitStc(kDabStcTimeoutMs); });
}

// uses-cert: stamp GOLD B491-B824-F59D-C03A
RadioStatus DabTuner::measure()
{
    std::array<std::uint8_t, kDigradReplyBytes> buffer{};
    return link_
        .query(dabDigradStatus(StcAck::Acknowledge), buffer)
        .and_then(parseDigradStatus)
        .transform([&](const DabSignal& read) { signal_ = read; });
}

}  // namespace radio
