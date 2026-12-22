// uses-cert: stamp-file GOLD 7051-5762-8713-120C
/// @file
/// The data blocks of a digital service and the command that reads them.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "core/id.hpp"
#include "radio/dab_command.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_command.hpp"
#include "radio/si_reply.hpp"

namespace radio {

/// Where the payload of a block comes from (DATA_SRC).
enum class DataSource : std::uint8_t { Standard, PadData, PadLabel };

/// DSCTy of a block; only the values the radio reads have a name.
enum class DataServiceType : std::uint8_t { Unspecified = 0, Mot = 60 };

/// State of the data service (SRV_STATE).
enum class ServiceState : std::uint8_t {
    Playing,
    LastBlock,
    Overflow,
    NewObject,
    Errored
};

/// Tag of the number of a block inside its object.
// uses-cert: stamp GOLD 1E65-3CE6-72F7-3709
struct BlockNumberTag {
    using Rep = std::uint16_t;
};

/// Tag of the number of blocks of an object.
// uses-cert: stamp GOLD E8C4-EE7D-F435-B79A
struct BlockTotalTag {
    using Rep = std::uint16_t;
};

/// SEG_NUM and NUM_SEGS; a total of zero means unknown.
// uses-cert: stamp GOLD 2A43-F268-C60C-57E6
struct BlockPart {
    core::Id<BlockNumberTag> number{0};
    core::Id<BlockTotalTag> total{0};
};

/// One block of data. The payload points into the reply it was read from.
// uses-cert: stamp GOLD A4E7-A7F3-4162-A979
struct ServiceDataBlock {
    DataSource source{DataSource::Standard};
    DataServiceType dscty{DataServiceType::Unspecified};
    /// The service and component that sent it.
    DabServiceRef from{};
    ServiceState state{ServiceState::Playing};
    BlockPart part{};
    std::span<const std::byte> payload{};
};

/// Whether the chip lost blocks since they were last taken.
enum class QueueLoss : std::uint8_t { None, Overflow };

/// What the queue of the chip holds.
// uses-cert: stamp GOLD 7E05-45B0-F3CD-62A8
struct QueueStatus {
    QueueLoss loss{QueueLoss::None};
    /// Blocks waiting to be taken.
    std::size_t waiting{0};
};

/// What taking a block does with the interrupt.
enum class ServiceDataAck : std::uint8_t { Keep, Acknowledge };

/// GET_DIGITAL_SERVICE_DATA that takes the next block.
[[nodiscard]] SiCommand takeServiceData(ServiceDataAck ack) noexcept;

/// GET_DIGITAL_SERVICE_DATA that only looks at the queue (STATUS_ONLY).
[[nodiscard]] SiCommand peekServiceData() noexcept;

/// What the queue holds; BadReply when the header is short.
[[nodiscard]] RadioResult<QueueStatus> parseQueueStatus(
    const SiReply& reply) noexcept;

/// Bytes a reply must have to carry the block this header describes.
[[nodiscard]] RadioResult<std::size_t> blockReplyBytes(
    const SiReply& header) noexcept;

/// The block of a reply, nothing when it carries no byte. BadReply when the
/// header is short, a field is out of range or BYTE_COUNT does not fit.
[[nodiscard]] RadioResult<std::optional<ServiceDataBlock>> parseServiceBlock(
    const SiReply& reply) noexcept;

}  // namespace radio
