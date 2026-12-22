// uses-cert: stamp-file GOLD 8E42-D027-BACE-0B55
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

/// Asks for the list and reads its SIZE, checked against the buffer.
// uses-cert: stamp GOLD 53C4-3F09-F61D-4873
RadioResult<std::size_t> listSizeOf(TunerLink& link,
                                    std::span<std::uint8_t> head)
{
    const auto reply = link.query(getDigitalServiceList(), head);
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

}  // namespace

// uses-cert: stamp GOLD C682-4D46-72FA-AEE9
DabTuner::DabTuner(SiTransport& transport,
                   const IBootStatus& boot,
                   StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Dab)
{
}

// uses-cert: stamp GOLD 30FD-6D02-1546-A54F
RadioStatus DabTuner::setFrequencyList()
{
    return link_.requireBand().and_then([&] {
        return link_.sendBytes(dabSetFreqList());
    });
}

// uses-cert: stamp GOLD DE6D-4453-D667-2480
RadioStatus DabTuner::tune(DabChannel channel)
{
    signal_.reset();
    list_.reset();
    return link_.requireBand()
        .and_then([&] { return startTune(link_, channel); })
        .and_then([&] { return measure(StcAck::Acknowledge); });
}

// uses-cert: stamp GOLD 7488-1B6B-955E-3DE6
RadioStatus DabTuner::refresh()
{
    signal_.reset();
    const RadioStatus ready = link_.requireBand();
    if (!ready) {
        return ready;
    }
    return measure(StcAck::Keep);
}

// uses-cert: stamp GOLD 56E0-A6CE-0E42-C9AA
std::optional<DabSignal> DabTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD FAF0-42FE-87DC-AD9C
RadioStatus DabTuner::loadServiceList()
{
    list_.reset();
    return link_.requireBand()
        .and_then([&] {
            return listSizeOf(link_,
                              std::span(reply_).first(kListSizeReplyBytes));
        })
        .and_then([&](std::size_t size) { return readList(size); });
}

// uses-cert: stamp GOLD 9AE6-26D4-1409-8866
std::optional<ServiceList> DabTuner::serviceList() const noexcept
{
    return list_;
}

// uses-cert: stamp GOLD BF02-E764-B1DD-86D9
RadioStatus DabTuner::refreshServiceList()
{
    std::array<std::uint8_t, kEventReplyBytes> buffer{};
    const auto news = link_.requireBand()
                          .and_then([&] {
                              return link_.query(dabTakeEvents(), buffer);
                          })
                          .and_then(parseEventStatus);
    if (!news) {
        return std::unexpected(news.error());
    }
    return *news == ListNews::Ready ? loadServiceList() : RadioStatus{};
}

// uses-cert: stamp GOLD 5DDC-FA66-5317-AD22
RadioStatus DabTuner::startService(const DabServiceRef& service)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(startDigitalService(service)); });
}

// uses-cert: stamp GOLD 12BD-ABB7-A58C-3C8A
RadioStatus DabTuner::stopService(const DabServiceRef& service)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(stopDigitalService(service)); });
}

// uses-cert: stamp GOLD 3600-FF84-514B-52A9
RadioStatus DabTuner::readList(std::size_t size)
{
    return link_.read(std::span(reply_).first(kStcReplyBytes + size))
        .and_then([](const SiReply& reply) {
            return parseServiceList(reply.payload());
        })
        .transform([&](const ServiceList& read) { list_ = read; });
}

// uses-cert: stamp GOLD CB20-86C0-9F03-0D94
RadioStatus DabTuner::measure(StcAck ack)
{
    std::array<std::uint8_t, kDigradReplyBytes> buffer{};
    return link_
        .query(dabDigradStatus(ack), buffer)
        .and_then(parseDigradStatus)
        .transform([&](const DabSignal& read) { signal_ = read; });
}

}  // namespace radio
