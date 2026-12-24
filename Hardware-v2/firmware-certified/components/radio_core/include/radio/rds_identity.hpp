// uses-cert: stamp-file GOLD AFAD-50E5-8F1D-20C0
/// @file
/// PI and PTY, which every group carries.
#pragma once

#include <optional>

#include "radio/rds_confirm.hpp"
#include "radio/rds_group.hpp"
#include "radio/rds_values.hpp"

namespace radio {

/// Who the station is and what kind of programme it sends.
// uses-cert: stamp GOLD 79D7-4007-8B8C-0DA2
class RdsIdentity {
public:
    /// Takes the PI of block A and the PTY of block B.
    void apply(const RdsGroup& group) noexcept;

    /// The PI, once confirmed.
    [[nodiscard]] std::optional<RdsProgramId> programId() const noexcept;

    /// The PTY, once confirmed.
    [[nodiscard]] std::optional<ProgrammeType> programmeType()
        const noexcept;

    /// Forgets the station.
    void reset() noexcept;

private:
    RdsConfirm<RdsProgramId> pi_;
    RdsConfirm<ProgrammeType> pty_;
};

}  // namespace radio
