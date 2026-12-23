// uses-cert: stamp-file GOLD A3F9-D730-D0BD-559D
/// @file
/// The DAB tuner.

#include "radio/dab_tuner.hpp"

#include <array>
#include <span>

#include "reply_bytes.hpp"

namespace radio {

namespace {

/// Clears the old STC and tunes.
// uses-cert: stamp GOLD 8BC3-ACAE-ACCA-71E5
RadioStatus sendTune(TunerLink& link, DabChannel channel,
                     AntennaCapacitor capacitor)
{
    return link.send(dabDigradStatus(StcAck::Acknowledge))
        .and_then([&] { return link.send(dabTuneFreq(channel, capacitor)); });
}

/// Asks for the list and answers its length, SIZE and the bytes SIZE
/// counts, checked against the buffer.
// uses-cert: stamp GOLD 24BD-2FD5-91D0-97EC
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

// uses-cert: stamp GOLD F79E-3F5A-4F73-A75B
DabTuner::DabTuner(SiTransport& transport,
                   const IBootStatus& boot,
                   StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Dab)
{
}

// uses-cert: stamp GOLD 3AA9-FA08-0826-F651
RadioStatus DabTuner::setFrequencyList()
{
    return link_.requireBand().and_then([&] {
        return link_.sendBytes(dabSetFreqList());
    });
}

// uses-cert: stamp GOLD DBB8-0782-3EA9-FBF7
RadioStatus DabTuner::tune(DabChannel channel, AntennaCapacitor capacitor)
{
    return beginTune(channel, capacitor)
        .and_then([&] { return link_.waitStc(kDabStcTimeout); })
        .and_then([&] { return completeTune(); });
}

// uses-cert: stamp GOLD 1292-D5BC-B0B5-835B
RadioStatus DabTuner::beginTune(DabChannel channel,
                                AntennaCapacitor capacitor)
{
    signal_.reset();
    list_.reset();
    listPending_ = false;
    return link_.requireBand().and_then(
        [&] { return sendTune(link_, channel, capacitor); });
}

// uses-cert: stamp GOLD 07F1-286A-D2B3-F28E
RadioStatus DabTuner::completeTune()
{
    return link_.requireBand()
        .and_then([&] { return measureDab(link_, StcAck::Acknowledge); })
        .transform([&](const DabSignal& read) { signal_ = read; });
}

// uses-cert: stamp GOLD 761E-9CA3-6C8C-2DA6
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

// uses-cert: stamp GOLD 7B7A-BA75-083B-4100
std::optional<DabSignal> DabTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD 03EF-F292-ED75-E64E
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

// uses-cert: stamp GOLD 71B9-6116-C06D-4D46
std::optional<ServiceList> DabTuner::serviceList() const noexcept
{
    return list_;
}

// uses-cert: stamp GOLD B2A0-D8CE-ED4F-83E7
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

// uses-cert: stamp GOLD A531-8257-6EDB-1EC4
DabEventLog& DabTuner::events() noexcept
{
    return events_;
}

// uses-cert: stamp GOLD 5964-F46E-BC3E-241B
RadioStatus DabTuner::sendService(const SiCommand& command)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(command); });
}

}  // namespace radio
