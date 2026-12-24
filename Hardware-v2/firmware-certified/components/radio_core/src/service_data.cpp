// uses-cert: stamp-file GOLD 08E6-0DA8-8607-1286
/// @file
/// Reading of GET_DIGITAL_SERVICE_DATA.

#include "radio/service_data.hpp"

#include "command_bytes.hpp"
#include "radio/service_data_constants.hpp"
#include "reply_bytes.hpp"

namespace radio {

namespace {

/// The payload of a reply that holds a whole header.
// uses-cert: stamp GOLD E694-5141-6DCC-F59D
RadioResult<std::span<const std::uint8_t>> headerOf(
    const SiReply& reply) noexcept
{
    if (reply.payload().size() < kDataHeaderBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return reply.payload();
}

/// The fields of the header that must be one of a few values.
// uses-cert: stamp GOLD BC94-33F8-8775-8A78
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
// uses-cert: stamp GOLD AB36-3F75-5C6E-CE68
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

// uses-cert: stamp GOLD 44E1-890C-6C85-A473
SiCommand takeServiceData(ServiceDataAck ack) noexcept
{
    const std::uint8_t arg1 =
        ack == ServiceDataAck::Acknowledge ? kDataAckArg : kNoArgument;
    return withArg1(kOpGetDigitalServiceData, arg1);
}

// uses-cert: stamp GOLD BB03-6A3C-8A84-FBAE
SiCommand peekServiceData() noexcept
{
    return withArg1(kOpGetDigitalServiceData, kDataStatusOnlyArg);
}

// uses-cert: stamp GOLD 069B-41B0-8038-BCB2
RadioResult<QueueStatus> parseQueueStatus(const SiReply& reply) noexcept
{
    return headerOf(reply).transform(
        [](std::span<const std::uint8_t> bytes) {
            const bool lost = (bytes[kDataFlagsAt] & kDataOverflowBit) != 0;
            return QueueStatus{lost ? QueueLoss::Overflow : QueueLoss::None,
                               bytes[kDataBuffersAt]};
        });
}

// uses-cert: stamp GOLD 81DB-8D95-FFE2-2ADF
RadioResult<std::size_t> blockReplyBytes(const SiReply& header) noexcept
{
    return headerOf(header).transform(
        [](std::span<const std::uint8_t> bytes) {
            return kDataHeaderReplyBytes + readLe16(bytes, kDataByteCountAt);
        });
}

// uses-cert: stamp GOLD A7D9-F6A3-8B86-B2A7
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
