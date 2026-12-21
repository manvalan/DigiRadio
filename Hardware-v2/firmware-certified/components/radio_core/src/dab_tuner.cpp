// uses-cert: stamp-file GOLD EE06-E687-D25F-CF1E
/// @file
/// The DAB tuner.

#include "radio/dab_tuner.hpp"

#include <array>
#include <span>

#include "reply_bytes.hpp"

namespace radio {

// uses-cert: stamp GOLD F358-DF2F-6200-DBF5
DabTuner::DabTuner(SiTransport& transport,
                   const IBootStatus& boot,
                   StcWaiter& stc) noexcept
    : link_(transport, boot, stc, Band::Dab)
{
}

// uses-cert: stamp GOLD 62CB-734C-3946-4268
RadioStatus DabTuner::setFrequencyList()
{
    return link_.requireBand().and_then([&] {
        return link_.sendBytes(dabSetFreqList());
    });
}

// uses-cert: stamp GOLD 4197-6E71-8355-6F7E
RadioStatus DabTuner::tune(DabChannel channel)
{
    signal_.reset();
    list_.reset();
    return link_.requireBand()
        .and_then([&] { return startTune(channel); })
        .and_then([&] { return measure(); });
}

// uses-cert: stamp GOLD 30F7-1A70-AED4-E500
std::optional<DabSignal> DabTuner::signal() const noexcept
{
    return signal_;
}

// uses-cert: stamp GOLD D9FE-504F-6784-D575
RadioStatus DabTuner::loadServiceList()
{
    list_.reset();
    return link_.requireBand()
        .and_then([&] { return readListSize(); })
        .and_then([&](std::size_t size) { return readList(size); });
}

// uses-cert: stamp GOLD 2938-61AA-3F8C-8626
std::optional<ServiceList> DabTuner::serviceList() const noexcept
{
    return list_;
}

// uses-cert: stamp GOLD 3FE0-9A36-5EE8-9EBA
RadioStatus DabTuner::startService(const DabServiceRef& service)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(startDigitalService(service)); });
}

// uses-cert: stamp GOLD 960C-907C-519A-0B0E
RadioStatus DabTuner::stopService(const DabServiceRef& service)
{
    return link_.requireBand().and_then(
        [&] { return link_.send(stopDigitalService(service)); });
}

// uses-cert: stamp GOLD 48E4-68C8-D801-EF84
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

// uses-cert: stamp GOLD 67F9-5A20-CD1A-9FCC
RadioStatus DabTuner::readList(std::size_t size)
{
    return link_.read(std::span(reply_).first(kStcReplyBytes + size))
        .and_then([](const SiReply& reply) {
            return parseServiceList(reply.payload());
        })
        .transform([&](const ServiceList& read) { list_ = read; });
}

// uses-cert: stamp GOLD 0800-A321-EF2F-8829
RadioStatus DabTuner::startTune(DabChannel channel)
{
    return link_.send(dabDigradStatus(StcAck::Acknowledge))
        .and_then([&] { return link_.send(dabTuneFreq(channel)); })
        .and_then([&] { return link_.waitStc(kDabStcTimeoutMs); });
}

// uses-cert: stamp GOLD F3BF-F64E-BF5C-D154
RadioStatus DabTuner::measure()
{
    std::array<std::uint8_t, kDigradReplyBytes> buffer{};
    return link_
        .query(dabDigradStatus(StcAck::Acknowledge), buffer)
        .and_then(parseDigradStatus)
        .transform([&](const DabSignal& read) { signal_ = read; });
}

}  // namespace radio
