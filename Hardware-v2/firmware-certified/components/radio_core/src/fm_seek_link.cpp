// uses-cert: stamp-file GOLD 7F27-A225-8C1E-DDB2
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
// uses-cert: stamp GOLD B08C-53A6-EE2C-3ECE
SeekPhase phaseOf(const SiReply& reply, const FmSignal& signal) noexcept
{
    if (!stcReached(reply)) {
        return SeekPhase::Running;
    }
    return signal.validity == SignalValidity::Valid
               ? SeekPhase::Found : SeekPhase::BandLimit;
}

/// What BLTF says of a reply that parsed.
// uses-cert: stamp GOLD FA86-D5F1-30CC-CEE1
SeekReach reachOf(const SiReply& reply) noexcept
{
    const std::uint8_t flags = reply.payload()[kFmRsqFlagsAt];
    return (flags & kFmRsqBandLimitBit) != 0 ? SeekReach::BandEnd
                                             : SeekReach::More;
}

/// The reading of one FM_RSQ_STATUS reply.
// uses-cert: stamp GOLD 5665-8A6F-04F9-3C39
RadioResult<SeekReading> readingOf(const SiReply& reply) noexcept
{
    return parseFmRsq(reply).transform([&](const FmSignal& signal) {
        return SeekReading{phaseOf(reply, signal), signal, reachOf(reply)};
    });
}

}  // namespace

// uses-cert: stamp GOLD 005B-FCEC-5446-469D
FmSeekLink::FmSeekLink(const TunerLink& link) noexcept : link_(link)
{
}

// uses-cert: stamp GOLD 2CCC-9192-CB1E-7577
RadioStatus FmSeekLink::begin(SeekWay way, SeekWrap wrap)
{
    return link_.requireBand()
        .and_then([&] { return link_.send(fmRsqStatus(StcAck::Clear)); })
        .and_then([&] { return link_.send(fmSeekStart(way, wrap)); });
}

// uses-cert: stamp GOLD 061A-7A8F-7919-3939
RadioResult<SeekReading> FmSeekLink::read()
{
    std::array<std::uint8_t, kFmRsqReplyBytes> buffer{};
    return link_.query(fmRsqStatus(StcAck::Keep), buffer)
        .and_then(readingOf);
}

// uses-cert: stamp GOLD 4FA2-10D2-3713-5621
RadioStatus FmSeekLink::cancel()
{
    return link_.send(fmRsqCancel()).and_then([&] {
        return link_.waitStc(kFmStcTimeout);
    });
}

}  // namespace radio
