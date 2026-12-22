// uses-cert: stamp-file GOLD 079A-F8B0-B702-CB1D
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

// uses-cert: stamp GOLD ED1D-7F70-63E1-6EC8
DabTuner::DabTuner(SiTransport& transport,
                   const IBootStatus& boot,
                   StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Dab)
{
}

// uses-cert: stamp GOLD 67CA-FAA0-3D8E-3E09
RadioStatus DabTuner::setFrequencyList()
{
    return link_.requireBand().and_then([&] {
        return link_.sendBytes(dabSetFreqList());
    });
}

// uses-cert: stamp GOLD 994B-B041-9E3E-AA61
RadioStatus DabTuner::tune(DabChannel channel, AntennaCapacitor capacitor)
{
    return beginTune(channel, capacitor)
        .and_then([&] { return link_.waitStc(kDabStcTimeout); })
        .and_then([&] { return completeTune(); });
}

// uses-cert: stamp GOLD 8829-2422-DF72-55BF
RadioStatus DabTuner::beginTune(DabChannel channel,
                                AntennaCapacitor capacitor)
{
    signal_.reset();
    list_.reset();
    return link_.requireBand().and_then(
        [&] { return sendTune(link_, channel, capacitor); });
}

// uses-cert: stamp GOLD DF25-BD88-5AAD-A92F
RadioStatus DabTuner::completeTune()
{
    return link_.requireBand()
        .and_then([&] { return measureDab(link_, StcAck::Acknowledge); })
        .transform([&](const DabSignal& read) { signal_ = read; });
}

// uses-cert: stamp GOLD FBF6-8252-D6D2-7A45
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

// uses-cert: stamp GOLD 8AA0-32A2-5140-C5BA
std::optional<DabSignal> DabTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD 02D5-FBD0-E9B9-BECE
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

// uses-cert: stamp GOLD 990F-110A-2534-21E3
std::optional<ServiceList> DabTuner::serviceList() const noexcept
{
    return list_;
}

// uses-cert: stamp GOLD F68C-87AF-B968-C0B9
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

// uses-cert: stamp GOLD D25E-9763-9FBE-5D58
DabEventLog& DabTuner::events() noexcept
{
    return events_;
}

// uses-cert: stamp GOLD 32FC-E0FE-CD8C-6FD0
RadioStatus DabTuner::sendService(const SiCommand& command)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(command); });
}

}  // namespace radio
