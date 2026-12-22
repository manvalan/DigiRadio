// uses-cert: stamp-file GOLD 316F-C75F-B22C-0DDE
/// @file
/// The DAB tuner.

#include "radio/dab_tuner.hpp"

#include <array>
#include <span>

#include "reply_bytes.hpp"

namespace radio {

namespace {

/// Clears the old STC, tunes and waits for the new one.
// uses-cert: stamp GOLD 370F-6A9A-B751-177E
RadioStatus startTune(TunerLink& link, DabChannel channel,
                      AntennaCapacitor capacitor)
{
    return link.send(dabDigradStatus(StcAck::Acknowledge))
        .and_then([&] { return link.send(dabTuneFreq(channel, capacitor)); })
        .and_then([&] { return link.waitStc(kDabStcTimeout); });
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

/// Reads DAB_DIGRAD_STATUS.
// uses-cert: stamp GOLD 66D7-B403-99D0-AD68
RadioResult<DabSignal> measureDab(TunerLink& link, StcAck ack)
{
    std::array<std::uint8_t, kDigradReplyBytes> buffer{};
    return link.query(dabDigradStatus(ack), buffer)
        .and_then(parseDigradStatus);
}

/// Reads the list into buffer and parses it.
// uses-cert: stamp GOLD 31A7-D514-6F22-10A2
RadioResult<ServiceList> readList(TunerLink& link,
                                  std::span<std::uint8_t> buffer)
{
    return link.read(buffer).and_then([](const SiReply& reply) {
        return parseServiceList(reply.payload());
    });
}

}  // namespace

// uses-cert: stamp GOLD 4DD6-9686-6280-F3DB
DabTuner::DabTuner(SiTransport& transport,
                   const IBootStatus& boot,
                   StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Dab)
{
}

// uses-cert: stamp GOLD CE70-CCFE-4F44-AAF1
RadioStatus DabTuner::setFrequencyList()
{
    return link_.requireBand().and_then([&] {
        return link_.sendBytes(dabSetFreqList());
    });
}

// uses-cert: stamp GOLD E3F0-1963-749D-4A28
RadioStatus DabTuner::tune(DabChannel channel, AntennaCapacitor capacitor)
{
    signal_.reset();
    list_.reset();
    return link_.requireBand()
        .and_then([&] { return startTune(link_, channel, capacitor); })
        .and_then([&] { return measureDab(link_, StcAck::Acknowledge); })
        .transform([&](const DabSignal& read) { signal_ = read; });
}

// uses-cert: stamp GOLD 0CC8-C3D5-1D91-EEDD
RadioStatus DabTuner::refresh()
{
    signal_.reset();
    const RadioStatus ready = link_.requireBand();
    if (!ready) {
        return ready;
    }
    return measureDab(link_, StcAck::Keep)
        .transform([&](const DabSignal& read) { signal_ = read; });
}

// uses-cert: stamp GOLD 8AA5-E61D-3778-FD5D
std::optional<DabSignal> DabTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD A3C6-1FBC-8E80-A08E
RadioStatus DabTuner::loadServiceList()
{
    list_.reset();
    return link_.requireBand()
        .and_then([&] {
            return listSizeOf(link_,
                              std::span(reply_).first(kListSizeReplyBytes));
        })
        .and_then([&](std::size_t size) {
            return readList(link_,
                            std::span(reply_).first(kStcReplyBytes + size));
        })
        .transform([&](const ServiceList& read) { list_ = read; });
}

// uses-cert: stamp GOLD 296E-583D-5243-4FBB
std::optional<ServiceList> DabTuner::serviceList() const noexcept
{
    return list_;
}

// uses-cert: stamp GOLD BAC2-3B67-A94B-2801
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
    events_.add(*news);
    return news->hasServiceList() ? loadServiceList() : RadioStatus{};
}

// uses-cert: stamp GOLD FDBC-EA3F-F5B5-4B36
DabEventLog& DabTuner::events() noexcept
{
    return events_;
}

// uses-cert: stamp GOLD 0B21-D0E2-3D4A-EE34
RadioStatus DabTuner::sendService(const SiCommand& command)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(command); });
}

}  // namespace radio
