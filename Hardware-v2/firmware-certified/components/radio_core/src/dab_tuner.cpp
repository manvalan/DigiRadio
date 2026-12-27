// uses-cert: stamp-file GOLD 7E04-97CD-8EA0-5772
/// @file
/// The DAB tuner.

#include "radio/dab_tuner.hpp"

#include <array>
#include <span>

#include "reply_bytes.hpp"

namespace radio {

namespace {

/// Clears the old STC and tunes.
// uses-cert: stamp GOLD 0FD6-9EB9-5194-E1FF
RadioStatus sendTune(TunerLink& link, DabChannel channel,
                     AntennaCapacitor capacitor)
{
    return link.send(dabDigradStatus(StcAck::Acknowledge))
        .and_then([&] { return link.send(dabTuneFreq(channel, capacitor)); });
}

/// Asks for the list and answers its length, SIZE and the bytes SIZE
/// counts, checked against the buffer.
// uses-cert: stamp GOLD CC41-A8F6-A4F9-B6F7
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
    const std::size_t size =
        readLe16(reply->payload(), kListSizeAt) + kListSizeFieldBytes;
    if (size < kListHeaderBytes || size > kMaxReadableListBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return size;
}

/// Reads DAB_DIGRAD_STATUS.
// uses-cert: stamp GOLD 56E4-627F-05E7-636D
RadioResult<DabSignal> measureDab(TunerLink& link, StcAck ack)
{
    std::array<std::uint8_t, kDigradReplyBytes> buffer{};
    return link.query(dabDigradStatus(ack), buffer)
        .and_then(parseDigradStatus);
}

/// Reads the list into buffer and parses it.
// uses-cert: stamp GOLD 55CD-4FE8-E5F4-5AC2
RadioResult<ServiceList> readList(TunerLink& link,
                                  std::span<std::uint8_t> buffer)
{
    return link.read(buffer).and_then([](const SiReply& reply) {
        return parseServiceList(reply.payload());
    });
}

}  // namespace

// uses-cert: stamp GOLD DBC5-C31D-E796-777C
DabTuner::DabTuner(SiTransport& transport,
                   const IBootStatus& boot,
                   StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Dab)
{
}

// uses-cert: stamp GOLD 54BC-9E47-D863-D3E4
RadioStatus DabTuner::setFrequencyList()
{
    return link_.requireBand().and_then([&] {
        return link_.sendBytes(dabSetFreqList());
    });
}

// uses-cert: stamp GOLD 3E40-2768-849B-8B4E
RadioStatus DabTuner::tune(DabChannel channel, AntennaCapacitor capacitor)
{
    return beginTune(channel, capacitor)
        .and_then([&] { return link_.waitStc(kDabStcTimeout); })
        .and_then([&] { return completeTune(); });
}

// uses-cert: stamp GOLD 875A-6DBB-F355-78D5
RadioStatus DabTuner::beginTune(DabChannel channel,
                                AntennaCapacitor capacitor)
{
    signal_.reset();
    list_.reset();
    listPending_ = false;
    return link_.requireBand().and_then(
        [&] { return sendTune(link_, channel, capacitor); });
}

// uses-cert: stamp GOLD 2CC2-E84E-0C57-29D7
RadioStatus DabTuner::completeTune()
{
    return link_.requireBand()
        .and_then([&] { return measureDab(link_, StcAck::Acknowledge); })
        .transform([&](const DabSignal& read) { signal_ = read; });
}

// uses-cert: stamp GOLD 3BA3-0E9F-89AB-A882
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

// uses-cert: stamp GOLD 9FB0-7265-1D3B-AC64
std::optional<DabSignal> DabTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD EFEF-78B9-F2C5-4BD8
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

// uses-cert: stamp GOLD 5736-7634-1D1D-A1B7
const std::optional<ServiceList>& DabTuner::serviceList() const noexcept
{
    return list_;
}

// uses-cert: stamp GOLD 8DEE-CAD3-376B-F92C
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
    listPending_ = listPending_ || news->hasServiceList();
    if (!listPending_) {
        return {};
    }
    const RadioStatus loaded = loadServiceList();
    listPending_ = !loaded.has_value();
    return loaded;
}

// uses-cert: stamp GOLD 482C-5F54-1102-71B6
DabEventLog& DabTuner::events() noexcept
{
    return events_;
}

// uses-cert: stamp GOLD 01B7-9CE2-4CC9-7474
RadioStatus DabTuner::sendService(const SiCommand& command)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(command); });
}

}  // namespace radio
