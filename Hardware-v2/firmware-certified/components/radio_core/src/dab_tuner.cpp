// uses-cert: stamp-file GOLD 8E89-8564-C893-D34F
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

// uses-cert: stamp GOLD 9E3F-0A79-A2DF-9257
DabTuner::DabTuner(SiTransport& transport,
                   const IBootStatus& boot,
                   StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Dab)
{
}

// uses-cert: stamp GOLD 5A28-36EC-281A-5191
RadioStatus DabTuner::setFrequencyList()
{
    return link_.requireBand().and_then([&] {
        return link_.sendBytes(dabSetFreqList());
    });
}

// uses-cert: stamp GOLD DB52-C5D2-C4A0-6D6D
RadioStatus DabTuner::tune(DabChannel channel, AntennaCapacitor capacitor)
{
    return beginTune(channel, capacitor)
        .and_then([&] { return link_.waitStc(kDabStcTimeout); })
        .and_then([&] { return completeTune(); });
}

// uses-cert: stamp GOLD 1F58-A421-87AF-2D25
RadioStatus DabTuner::beginTune(DabChannel channel,
                                AntennaCapacitor capacitor)
{
    signal_.reset();
    list_.reset();
    listPending_ = false;
    return link_.requireBand().and_then(
        [&] { return sendTune(link_, channel, capacitor); });
}

// uses-cert: stamp GOLD 077F-A844-48F7-45FB
RadioStatus DabTuner::completeTune()
{
    return link_.requireBand()
        .and_then([&] { return measureDab(link_, StcAck::Acknowledge); })
        .transform([&](const DabSignal& read) { signal_ = read; });
}

// uses-cert: stamp GOLD 0832-BA04-7196-84A7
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

// uses-cert: stamp GOLD 2344-F9FA-3ED5-C5D9
std::optional<DabSignal> DabTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD 15BD-6D99-65DC-FA31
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

// uses-cert: stamp GOLD 533F-C79D-C00C-43C1
std::optional<ServiceList> DabTuner::serviceList() const noexcept
{
    return list_;
}

// uses-cert: stamp GOLD F8CA-149F-E0FF-BE7C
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

// uses-cert: stamp GOLD 5DA6-A242-4C60-F5C4
DabEventLog& DabTuner::events() noexcept
{
    return events_;
}

// uses-cert: stamp GOLD B3C3-68A9-D47A-0E32
RadioStatus DabTuner::sendService(const SiCommand& command)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(command); });
}

}  // namespace radio
