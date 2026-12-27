// uses-cert: stamp-file GOLD B558-F8DD-14F5-8D3A
/// @file
/// The DAB tuner.

#include "radio/dab_tuner.hpp"

#include <array>
#include <span>

#include "reply_bytes.hpp"

namespace radio {

namespace {

/// Clears the old STC and tunes.
// uses-cert: stamp GOLD 974F-C6F9-DD3E-8230
RadioStatus sendTune(TunerLink& link, DabChannel channel,
                     AntennaCapacitor capacitor, TuneInjection injection)
{
    return link.send(dabDigradStatus(StcAck::Acknowledge)).and_then([&] {
        return link.send(dabTuneFreq(channel, capacitor, injection));
    });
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

/// Reads the list into buffer and parses it into list.
// uses-cert: stamp GOLD 2863-BFC0-7DF5-8D9B
RadioStatus readList(TunerLink& link, std::span<std::uint8_t> buffer,
                     ServiceList& list)
{
    return link.read(buffer).and_then([&](const SiReply& reply) {
        return parseServiceList(reply.payload(), list);
    });
}

}  // namespace

// uses-cert: stamp GOLD A382-6C6E-3825-8DB6
DabTuner::DabTuner(SiTransport& transport,
                   const IBootStatus& boot,
                   StcWaiter& stc,
                   const ITuneInjection* injection) noexcept
    : link_(transport, boot, stc, Band::Dab), injection_(injection)
{
}

// uses-cert: stamp GOLD 12A4-1383-0552-5F19
RadioStatus DabTuner::setFrequencyList()
{
    return link_.requireBand().and_then([&] {
        return link_.sendBytes(dabSetFreqList());
    });
}

// uses-cert: stamp GOLD BCCF-A803-411F-AF33
RadioStatus DabTuner::tune(DabChannel channel, AntennaCapacitor capacitor)
{
    return beginTune(channel, capacitor)
        .and_then([&] { return link_.waitStc(kDabStcTimeout); })
        .and_then([&] { return completeTune(); });
}

// uses-cert: stamp GOLD 38B0-68AD-4627-EA29
RadioStatus DabTuner::beginTune(DabChannel channel,
                                AntennaCapacitor capacitor)
{
    signal_.reset();
    list_.reset();
    listPending_ = false;
    return link_.requireBand().and_then(
        [&] {
            return sendTune(link_, channel, capacitor,
                            injectionOf(injection_));
        });
}

// uses-cert: stamp GOLD 66B6-B6DA-89B0-E21F
RadioStatus DabTuner::completeTune()
{
    return link_.requireBand()
        .and_then([&] { return measureDab(link_, StcAck::Acknowledge); })
        .transform([&](const DabSignal& read) { signal_ = read; });
}

// uses-cert: stamp GOLD 40DE-708C-36C8-7590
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

// uses-cert: stamp GOLD E277-E614-2564-CA6A
std::optional<DabSignal> DabTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD 9FEF-56E4-0C33-7E8E
RadioStatus DabTuner::loadServiceList()
{
    list_.reset();
    const RadioStatus loaded =
        link_.requireBand()
            .and_then([&] {
                return listSizeOf(
                    link_, std::span(reply_).first(kListSizeReplyBytes));
            })
            .and_then([&](std::size_t size) {
                return readList(
                    link_, std::span(reply_).first(kStcReplyBytes + size),
                    list_.emplace());
            });
    if (!loaded) {
        list_.reset();
    }
    return loaded;
}

// uses-cert: stamp GOLD 258B-219F-9C05-F6CF
const std::optional<ServiceList>& DabTuner::serviceList() const noexcept
{
    return list_;
}

// uses-cert: stamp GOLD B093-FF2B-B37F-80B3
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

// uses-cert: stamp GOLD B2AF-EA71-143D-F9DE
DabEventLog& DabTuner::events() noexcept
{
    return events_;
}

// uses-cert: stamp GOLD 35C7-2903-3646-0692
RadioStatus DabTuner::sendService(const SiCommand& command)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(command); });
}

}  // namespace radio
