// uses-cert: stamp-file GOLD 21E5-E519-5DF8-74D2
/// @file
/// The reader of the data queue.

#include "radio/service_data_reader.hpp"

#include <algorithm>
#include <span>

namespace radio {

// uses-cert: stamp GOLD 908C-3222-0004-67A2
ServiceDataReader::ServiceDataReader(ServiceBlockBuffer& buffer) noexcept
    : buffer_(buffer)
{
}

// uses-cert: stamp GOLD D0E6-9352-E6BA-C5B8
RadioStatus ServiceDataReader::drain(TunerLink& link, IServiceDataSink& sink)
{
    const auto queue =
        link.requireBand().and_then([&] { return peek(link); });
    if (!queue) {
        return std::unexpected(queue.error());
    }
    if (queue->loss == QueueLoss::Overflow) {
        sink.note(DataLoss::Overflow);
    }
    RadioStatus outcome{};
    std::size_t left = std::min(queue->waiting, kDataBlocksPerDrain);
    for (; left > 0 && outcome; --left) {
        outcome = takeOne(link, sink);
    }
    return outcome;
}

// uses-cert: stamp GOLD D722-2EC6-2780-96AF
RadioResult<QueueStatus> ServiceDataReader::peek(TunerLink& link)
{
    const auto header =
        std::span(buffer_.bytes).first(kDataHeaderReplyBytes);
    return link.query(peekServiceData(), header)
        .and_then(parseQueueStatus);
}

// uses-cert: stamp GOLD AE0A-31B3-BD9D-9464
RadioStatus ServiceDataReader::takeOne(TunerLink& link,
                                       IServiceDataSink& sink)
{
    const auto header =
        std::span(buffer_.bytes).first(kDataHeaderReplyBytes);
    const auto bytes =
        link.query(takeServiceData(ServiceDataAck::Acknowledge), header)
            .and_then(blockReplyBytes);
    if (!bytes) {
        return std::unexpected(bytes.error());
    }
    if (*bytes > buffer_.bytes.size()) {
        sink.note(DataLoss::Discarded);
        return {};
    }
    return deliver(link, *bytes, sink);
}

// uses-cert: stamp GOLD 0900-2B67-356D-289A
RadioStatus ServiceDataReader::deliver(TunerLink& link,
                                       std::size_t bytes,
                                       IServiceDataSink& sink)
{
    const auto reply = link.read(std::span(buffer_.bytes).first(bytes));
    if (!reply) {
        return std::unexpected(reply.error());
    }
    const auto block = parseServiceBlock(*reply);
    if (!block) {
        sink.note(DataLoss::Discarded);
    } else if (*block) {
        sink.accept(**block);
    }
    return {};
}

}  // namespace radio
