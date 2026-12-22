// uses-cert: stamp-file GOLD CC9D-EBBE-7580-55BD
/// @file
/// Reading of GET_DIGITAL_SERVICE_DATA.

#include "radio/service_data.hpp"

#include "command_bytes.hpp"
#include "radio/service_data_constants.hpp"
#include "reply_bytes.hpp"

namespace radio {

namespace {

/// The payload of a reply that holds a whole header.
// uses-cert: stamp GOLD AE8F-D648-01B2-245C
RadioResult<std::span<const std::uint8_t>> headerOf(
    const SiReply& reply) noexcept
{
    if (reply.payload().size() < kDataHeaderBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return reply.payload();
}

/// The fields of the header that must be one of a few values.
// uses-cert: stamp GOLD 9CEC-CF81-E5D1-E7E1
RadioResult<ServiceDataBlock> kindOf(
    std::span<const std::uint8_t> bytes) noexcept
{
    const std::uint8_t source = bytes[kDataSourceAt] >> kDataSourceShift;
    const std::uint8_t state = bytes[kDataStateAt];
    if (source >= kDataSourceCount || state >= kServiceStateCount) {
        return std::unexpected(RadioError::BadReply);
    }
    ServiceDataBlock block;
    block.source = static_cast<DataSource>(source);
    block.state = static_cast<ServiceState>(state);
    block.dscty = static_cast<DataServiceType>(bytes[kDataSourceAt] &
                                               kDataTypeMask);
    return block;
}

/// Adds who sent the block and which part of its object it is.
// uses-cert: stamp GOLD 9041-5215-BA0E-8472
ServiceDataBlock addressed(ServiceDataBlock block,
                           std::span<const std::uint8_t> bytes) noexcept
{
    block.from = {DabServiceId{readLe32(bytes, kDataServiceAt)},
                  DabComponentId{readLe32(bytes, kDataComponentAt)}};
    block.part = {
        core::Id<BlockNumberTag>{readLe16(bytes, kDataNumberAt)},
        core::Id<BlockTotalTag>{readLe16(bytes, kDataTotalAt)}};
    return block;
}

}  // namespace

// uses-cert: stamp GOLD 20B9-E632-3627-937A
SiCommand takeServiceData(ServiceDataAck ack) noexcept
{
    const std::uint8_t arg1 =
        ack == ServiceDataAck::Acknowledge ? kDataAckArg : kNoArgument;
    return withArg1(kOpGetDigitalServiceData, arg1);
}

// uses-cert: stamp GOLD 95EB-7721-EE02-3E49
SiCommand peekServiceData() noexcept
{
    return withArg1(kOpGetDigitalServiceData, kDataStatusOnlyArg);
}

// uses-cert: stamp GOLD 95C1-500F-47F6-A5FB
RadioResult<QueueStatus> parseQueueStatus(const SiReply& reply) noexcept
{
    return headerOf(reply).transform(
        [](std::span<const std::uint8_t> bytes) {
            const bool lost = (bytes[kDataFlagsAt] & kDataOverflowBit) != 0;
            return QueueStatus{lost ? QueueLoss::Overflow : QueueLoss::None,
                               bytes[kDataBuffersAt]};
        });
}

// uses-cert: stamp GOLD 678F-FF6F-803A-441D
RadioResult<std::size_t> blockReplyBytes(const SiReply& header) noexcept
{
    return headerOf(header).transform(
        [](std::span<const std::uint8_t> bytes) {
            return kDataHeaderReplyBytes + readLe16(bytes, kDataByteCountAt);
        });
}

// uses-cert: stamp GOLD 0E73-D617-FA25-DCA0
RadioResult<std::optional<ServiceDataBlock>> parseServiceBlock(
    const SiReply& reply) noexcept
{
    const auto bytes = headerOf(reply);
    if (!bytes) {
        return std::unexpected(bytes.error());
    }
    const std::size_t count = readLe16(*bytes, kDataByteCountAt);
    if (count > bytes->size() - kDataHeaderBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    if (count == 0) {
        return std::nullopt;
    }
    return kindOf(*bytes).transform([&](const ServiceDataBlock& kind) {
        ServiceDataBlock block = addressed(kind, *bytes);
        block.payload =
            std::as_bytes(bytes->subspan(kDataHeaderBytes, count));
        return std::optional(block);
    });
}

}  // namespace radio
