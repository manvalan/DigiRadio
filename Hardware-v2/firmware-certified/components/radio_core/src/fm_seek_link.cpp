// uses-cert: stamp-file GOLD A3D6-3E2F-E4D4-F80D
/// @file
/// The seek commands.

#include "radio/fm_seek_link.hpp"

#include <array>
#include <cstdint>

#include "radio/fm_command.hpp"
#include "radio/tuner_constants.hpp"

namespace radio {

namespace {

/// Where a seek stands, from the status byte and the signal.
// uses-cert: stamp GOLD 818C-5278-866C-AD36
SeekPhase phaseOf(const SiReply& reply, const FmSignal& signal) noexcept
{
    if (!stcReached(reply)) {
        return SeekPhase::Running;
    }
    return signal.validity == SignalValidity::Valid
               ? SeekPhase::Found : SeekPhase::BandLimit;
}

/// What BLTF says of a reply that parsed.
// uses-cert: stamp GOLD 35DE-65EC-8D6A-AE2C
SeekReach reachOf(const SiReply& reply) noexcept
{
    const std::uint8_t flags = reply.payload()[kFmRsqFlagsAt];
    return (flags & kFmRsqBandLimitBit) != 0 ? SeekReach::BandEnd
                                             : SeekReach::More;
}

/// The reading of one FM_RSQ_STATUS reply.
// uses-cert: stamp GOLD F541-BF02-6854-1636
RadioResult<SeekReading> readingOf(const SiReply& reply) noexcept
{
    return parseFmRsq(reply).transform([&](const FmSignal& signal) {
        return SeekReading{phaseOf(reply, signal), signal, reachOf(reply)};
    });
}

}  // namespace

// uses-cert: stamp GOLD CCD4-0DAC-5D35-A1C9
FmSeekLink::FmSeekLink(const TunerLink& link) noexcept : link_(link)
{
}

// uses-cert: stamp GOLD 1832-0DAA-3400-B448
RadioStatus FmSeekLink::begin(SeekWay way, SeekWrap wrap)
{
    return link_.requireBand()
        .and_then([&] { return link_.send(fmRsqStatus(StcAck::Clear)); })
        .and_then([&] { return link_.send(fmSeekStart(way, wrap)); });
}

// uses-cert: stamp GOLD FE31-05E5-D46C-C93D
RadioResult<SeekReading> FmSeekLink::read()
{
    std::array<std::uint8_t, kFmRsqReplyBytes> buffer{};
    return link_.query(fmRsqStatus(StcAck::Keep), buffer)
        .and_then(readingOf);
}

// uses-cert: stamp GOLD 0886-E410-4857-034C
RadioStatus FmSeekLink::cancel()
{
    return link_.send(fmRsqCancel()).and_then([&] {
        return link_.waitStc(kFmStcTimeout);
    });
}

}  // namespace radio
