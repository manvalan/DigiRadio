// uses-cert: stamp-file GOLD 6400-49E4-5AF7-8B8D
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

// uses-cert: stamp GOLD 2210-4E8E-57B5-50E2
DabTuner::DabTuner(SiTransport& transport,
                   const IBootStatus& boot,
                   StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Dab)
{
}

// uses-cert: stamp GOLD 33EF-5975-5872-8598
RadioStatus DabTuner::setFrequencyList()
{
    return link_.requireBand().and_then([&] {
        return link_.sendBytes(dabSetFreqList());
    });
}

// uses-cert: stamp GOLD 355B-9A87-A5E5-C0C4
RadioStatus DabTuner::tune(DabChannel channel)
{
    signal_.reset();
    list_.reset();
    return link_.requireBand()
        .and_then([&] { return startTune(link_, channel); })
        .and_then([&] { return measure(); });
}

// uses-cert: stamp GOLD 21B5-559A-5EE9-05D1
std::optional<DabSignal> DabTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD 8A04-8A08-FE1A-0320
RadioStatus DabTuner::loadServiceList()
{
    list_.reset();
    return link_.requireBand()
        .and_then([&] { return readListSize(); })
        .and_then([&](std::size_t size) { return readList(size); });
}

// uses-cert: stamp GOLD 90BF-434C-1040-C47D
std::optional<ServiceList> DabTuner::serviceList() const noexcept
{
    return list_;
}

// uses-cert: stamp GOLD 7C20-5195-68F9-E71E
RadioStatus DabTuner::startService(const DabServiceRef& service)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(startDigitalService(service)); });
}

// uses-cert: stamp GOLD 38C5-23A1-CBF8-03BC
RadioStatus DabTuner::stopService(const DabServiceRef& service)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(stopDigitalService(service)); });
}

// uses-cert: stamp GOLD 090D-BB2A-9C1D-589F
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

// uses-cert: stamp GOLD DB58-EDC0-A110-50AD
RadioStatus DabTuner::readList(std::size_t size)
{
    return link_.read(std::span(reply_).first(kStcReplyBytes + size))
        .and_then([](const SiReply& reply) {
            return parseServiceList(reply.payload());
        })
        .transform([&](const ServiceList& read) { list_ = read; });
}

// uses-cert: stamp GOLD 4016-D4B3-36B1-BE7A
RadioStatus DabTuner::measure()
{
    std::array<std::uint8_t, kDigradReplyBytes> buffer{};
    return link_
        .query(dabDigradStatus(StcAck::Acknowledge), buffer)
        .and_then(parseDigradStatus)
        .transform([&](const DabSignal& read) { signal_ = read; });
}

}  // namespace radio
