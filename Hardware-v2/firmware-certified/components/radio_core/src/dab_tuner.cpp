// uses-cert: stamp-file GOLD 0D77-D9E2-C29B-5BC3
/// @file
/// The DAB tuner.

#include "radio/dab_tuner.hpp"

#include <array>
#include <span>

#include "reply_bytes.hpp"

namespace radio {

// uses-cert: stamp GOLD 28A3-81B5-A124-BA72
DabTuner::DabTuner(SiTransport& transport,
                   const IBootStatus& boot,
                   StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Dab)
{
}

// uses-cert: stamp GOLD 9322-02F3-4A13-D3C7
RadioStatus DabTuner::setFrequencyList()
{
    return link_.requireBand().and_then([&] {
        return link_.sendBytes(dabSetFreqList());
    });
}

// uses-cert: stamp GOLD 0B82-CA21-CE83-910A
RadioStatus DabTuner::tune(DabChannel channel)
{
    signal_.reset();
    list_.reset();
    return link_.requireBand()
        .and_then([&] { return startTune(channel); })
        .and_then([&] { return measure(); });
}

// uses-cert: stamp GOLD 7562-4231-33FB-EE4A
std::optional<DabSignal> DabTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD 251B-94BF-B128-076D
RadioStatus DabTuner::loadServiceList()
{
    list_.reset();
    return link_.requireBand()
        .and_then([&] { return readListSize(); })
        .and_then([&](std::size_t size) { return readList(size); });
}

// uses-cert: stamp GOLD 8D40-B16E-C6CA-F6EA
std::optional<ServiceList> DabTuner::serviceList() const noexcept
{
    return list_;
}

// uses-cert: stamp GOLD 3EBC-FD1A-DEDA-9439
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

// uses-cert: stamp GOLD 2999-0C09-97A5-BBE5
RadioStatus DabTuner::readList(std::size_t size)
{
    return link_.read(std::span(reply_).first(kStcReplyBytes + size))
        .and_then([](const SiReply& reply) {
            return parseServiceList(reply.payload());
        })
        .transform([&](const ServiceList& read) { list_ = read; });
}

// uses-cert: stamp GOLD 0E9E-2D2E-8CEF-C56E
RadioStatus DabTuner::startTune(DabChannel channel)
{
    return link_.send(dabDigradStatus(StcAck::Acknowledge))
        .and_then([&] { return link_.send(dabTuneFreq(channel)); })
        .and_then([&] { return link_.waitStc(kDabStcTimeoutMs); });
}

// uses-cert: stamp GOLD 731D-6D30-2142-4F67
RadioStatus DabTuner::measure()
{
    std::array<std::uint8_t, kDigradReplyBytes> buffer{};
    return link_
        .query(dabDigradStatus(StcAck::Acknowledge), buffer)
        .and_then(parseDigradStatus)
        .transform([&](const DabSignal& read) { signal_ = read; });
}

}  // namespace radio
