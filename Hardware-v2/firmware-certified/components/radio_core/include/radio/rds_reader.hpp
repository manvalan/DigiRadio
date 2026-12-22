// uses-cert: stamp-file GOLD 5BAF-BC07-E669-D929
/// @file
/// Empties the RDS FIFO of the chip.
#pragma once

#include <cstdint>

#include "core/point.hpp"
#include "radio/fm_rds_command.hpp"
#include "radio/radio_error.hpp"
#include "radio/rds_decoder.hpp"
#include "radio/tuner_link.hpp"

namespace radio {

/// How one turn over the FIFO went.
// uses-cert: stamp GOLD C0CE-BA93-CA2E-4E3D
struct RdsDrain {
    /// Groups read.
    std::uint32_t read = 0;
    /// Groups dropped because block B was lost.
    std::uint32_t rejected = 0;
    /// Replies that said the chip had dropped groups.
    std::uint32_t losses = 0;
    /// Synchronization at the last reply.
    RdsSync sync = RdsSync::Lost;
};

/// Reads FM_RDS_STATUS until the FIFO is empty, kRdsDrainLimit times at
/// most.
// uses-cert: stamp GOLD 90A3-C81C-5EEA-AD2F
class RdsReader {
public:
    /// The collaborators of the link must outlive the reader.
    explicit RdsReader(const TunerLink& link) noexcept;

    /// Gives every group to the decoder. NotBooted or WrongBand without
    /// using the bus; a read that fails ends the turn with its error.
    [[nodiscard]] RadioResult<RdsDrain> drain(RdsDecoder& decoder,
                                              core::Instant<core::ms> at);

private:
    /// One FM_RDS_STATUS.
    [[nodiscard]] RadioResult<FmRdsReply> readOne();

    TunerLink link_;
};

}  // namespace radio
