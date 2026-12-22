// uses-cert: stamp-file GOLD 2293-C7FD-DCBF-6769
/// @file
/// FM_RDS_STATUS: its bytes and its reply.
#pragma once

#include <cstddef>
#include <optional>

#include "radio/radio_error.hpp"
#include "radio/rds_group.hpp"
#include "radio/rds_types.hpp"
#include "radio/si_command.hpp"
#include "radio/si_reply.hpp"

namespace radio {

/// What one FM_RDS_STATUS says.
// uses-cert: stamp GOLD 2ADF-5F0B-0790-743F
struct FmRdsReply {
    /// Synchronized now.
    RdsSync sync = RdsSync::Lost;
    /// Groups dropped since the read before.
    RdsLoss loss = RdsLoss::None;
    /// Groups in the FIFO, this one included.
    std::size_t used = 0;
    /// The oldest group; empty when the FIFO is.
    std::optional<RdsGroup> group{};
};

/// The command that reads and removes the oldest group.
[[nodiscard]] SiCommand fmRdsStatus(RdsIrq irq) noexcept;

/// BadReply when the reply is short or counts more groups than the FIFO
/// holds; CommandRejected or NotReady as the status says.
[[nodiscard]] RadioResult<FmRdsReply> parseFmRds(
    const SiReply& reply) noexcept;

}  // namespace radio
