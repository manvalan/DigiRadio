// uses-cert: stamp-file GOLD 22C6-A4AC-3355-EC35
/// @file
/// The DAB tuner.

#include "radio/dab_tuner.hpp"

#include <array>
#include <span>

#include "reply_bytes.hpp"

namespace radio {

namespace {

/// Clears the old STC, tunes and waits for the new one.
// uses-cert: stamp GOLD 2AEF-B633-F9BD-4919
RadioStatus startTune(TunerLink& link, DabChannel channel,
                      AntennaCapacitor capacitor)
{
    return link.send(dabDigradStatus(StcAck::Acknowledge))
        .and_then([&] { return link.send(dabTuneFreq(channel, capacitor)); })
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

// uses-cert: stamp GOLD C141-277A-888C-5086
DabTuner::DabTuner(SiTransport& transport,
                   const IBootStatus& boot,
                   StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Dab)
{
}

// uses-cert: stamp GOLD E712-A06D-C9DA-3431
RadioStatus DabTuner::setFrequencyList()
{
    return link_.requireBand().and_then([&] {
        return link_.sendBytes(dabSetFreqList());
    });
}

// uses-cert: stamp GOLD B830-F97F-1965-47B3
RadioStatus DabTuner::tune(DabChannel channel, AntennaCapacitor capacitor)
{
    signal_.reset();
    list_.reset();
    return link_.requireBand()
        .and_then([&] { return startTune(link_, channel, capacitor); })
        .and_then([&] { return measure(StcAck::Acknowledge); });
}

// uses-cert: stamp GOLD 5A11-F990-C41E-6209
RadioStatus DabTuner::refresh()
{
    signal_.reset();
    const RadioStatus ready = link_.requireBand();
    if (!ready) {
        return ready;
    }
    return measure(StcAck::Keep);
}

// uses-cert: stamp GOLD 65F3-215D-96D3-C9EC
std::optional<DabSignal> DabTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD A7A0-DC9C-865C-DC44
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

// uses-cert: stamp GOLD DCD8-7295-2B51-5E4A
std::optional<ServiceList> DabTuner::serviceList() const noexcept
{
    return list_;
}

// uses-cert: stamp GOLD 4B3C-CF58-910A-0F34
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

// uses-cert: stamp GOLD B074-AD8B-D7D9-F939
RadioStatus DabTuner::startService(const DabServiceRef& service)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(startDigitalService(service)); });
}

// uses-cert: stamp GOLD FC16-D853-684D-D43C
RadioStatus DabTuner::stopService(const DabServiceRef& service)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(stopDigitalService(service)); });
}

// uses-cert: stamp GOLD 6D86-DD7D-51E4-0F83
RadioStatus DabTuner::readList(std::size_t size)
{
    return link_.read(std::span(reply_).first(kStcReplyBytes + size))
        .and_then([](const SiReply& reply) {
            return parseServiceList(reply.payload());
        })
        .transform([&](const ServiceList& read) { list_ = read; });
}

// uses-cert: stamp GOLD 183E-09C0-47BA-596F
RadioStatus DabTuner::measure(StcAck ack)
{
    std::array<std::uint8_t, kDigradReplyBytes> buffer{};
    return link_
        .query(dabDigradStatus(ack), buffer)
        .and_then(parseDigradStatus)
        .transform([&](const DabSignal& read) { signal_ = read; });
}

}  // namespace radio
