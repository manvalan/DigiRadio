// uses-cert: stamp-file GOLD A4D6-677C-984A-F14F
/// @file
/// The DAB tuner.

#include "radio/dab_tuner.hpp"

#include <array>
#include <span>

#include "reply_bytes.hpp"

namespace radio {

namespace {

/// Clears the old STC, tunes and waits for the new one.
// uses-cert: stamp GOLD 4B8E-6FDC-4563-10F6
RadioStatus startTune(TunerLink& link, DabChannel channel)
{
    return link.send(dabDigradStatus(StcAck::Acknowledge))
        .and_then([&] { return link.send(dabTuneFreq(channel)); })
        .and_then([&] { return link.waitStc(kDabStcTimeoutMs); });
}

}  // namespace

// uses-cert: stamp GOLD 3824-6049-CDA1-9128
DabTuner::DabTuner(SiTransport& transport,
                   const IBootStatus& boot,
                   StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Dab)
{
}

// uses-cert: stamp GOLD C1DD-6357-14B8-94CE
RadioStatus DabTuner::setFrequencyList()
{
    return link_.requireBand().and_then([&] {
        return link_.sendBytes(dabSetFreqList());
    });
}

// uses-cert: stamp GOLD 08A3-F317-54BB-A4EC
RadioStatus DabTuner::tune(DabChannel channel)
{
    signal_.reset();
    list_.reset();
    return link_.requireBand()
        .and_then([&] { return startTune(link_, channel); })
        .and_then([&] { return measure(StcAck::Acknowledge); });
}

// uses-cert: stamp GOLD F7CC-F25F-8174-C580
RadioStatus DabTuner::refresh()
{
    signal_.reset();
    const RadioStatus ready = link_.requireBand();
    if (!ready) {
        return ready;
    }
    return measure(StcAck::Keep);
}

// uses-cert: stamp GOLD A1BE-C054-C7C9-8744
std::optional<DabSignal> DabTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD 7D62-712E-F5AE-D3DC
RadioStatus DabTuner::loadServiceList()
{
    list_.reset();
    return link_.requireBand()
        .and_then([&] { return readListSize(); })
        .and_then([&](std::size_t size) { return readList(size); });
}

// uses-cert: stamp GOLD BACF-7DEE-156F-8A26
std::optional<ServiceList> DabTuner::serviceList() const noexcept
{
    return list_;
}

// uses-cert: stamp GOLD C1F4-2D5E-5245-A5EF
RadioStatus DabTuner::startService(const DabServiceRef& service)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(startDigitalService(service)); });
}

// uses-cert: stamp GOLD A388-574B-CED4-FA21
RadioStatus DabTuner::stopService(const DabServiceRef& service)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(stopDigitalService(service)); });
}

// uses-cert: stamp GOLD 0B23-06CC-BB05-3323
RadioResult<std::size_t> DabTuner::readListSize()
{
    const auto head = std::span(reply_).first(kListSizeReplyBytes);
    const auto reply = link_.query(getDigitalServiceList(), head);
    if (!reply) {
        return std::unexpected(reply.error());
    }
    if (reply->payload().size() < kListSizeFieldBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    const std::size_t size = readLe16(reply->payload(), kListSizeAt);
    if (size < kListHeaderBytes || size > kMaxReadableListBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return size;
}

// uses-cert: stamp GOLD 30F7-024C-6246-CBF0
RadioStatus DabTuner::readList(std::size_t size)
{
    return link_.read(std::span(reply_).first(kStcReplyBytes + size))
        .and_then([](const SiReply& reply) {
            return parseServiceList(reply.payload());
        })
        .transform([&](const ServiceList& read) { list_ = read; });
}

// uses-cert: stamp GOLD 64CB-C93D-2A45-7002
RadioStatus DabTuner::measure(StcAck ack)
{
    std::array<std::uint8_t, kDigradReplyBytes> buffer{};
    return link_
        .query(dabDigradStatus(ack), buffer)
        .and_then(parseDigradStatus)
        .transform([&](const DabSignal& read) { signal_ = read; });
}

}  // namespace radio
