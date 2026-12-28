// uses-cert: stamp-file GOLD 4273-5948-15BB-5BF4
/// @file
/// What the crystal job found, shared between the radio task and the
/// readers.
#pragma once

#include <mutex>
#include <optional>

#include "radio/calibration_outcome.hpp"
#include "radio/crystal_types.hpp"
#include "radio/xtal_error.hpp"

namespace radio {

/// The findings of the last crystal job of this boot.
// uses-cert: stamp GOLD 29DE-CC93-F185-34DF
struct CrystalFindings {
    /// The values in use when it started: the proposal holds for them only.
    std::optional<PowerUpParams> base{};
    /// The proposal of a job that ended with one.
    std::optional<CrystalProposal> proposal{};
    /// Why a job that ended gives none.
    std::optional<XtalError> error{};
};

/// Keeps the findings in RAM: a restart of the board forgets them. Every
/// call takes the lock; only the radio task writes.
// uses-cert: stamp GOLD 3EA6-12AC-7F59-6FE9
class CrystalBox {
public:
    /// Forgets the last findings: a job starts with these values in use.
    void begin(const PowerUpParams& base);

    /// The job ended with a proposal.
    void propose(const CrystalProposal& proposal);

    /// The job ended without one.
    void fail(XtalError error);

    /// A copy of the findings.
    [[nodiscard]] CrystalFindings findings() const;

private:
    mutable std::mutex mutex_;
    CrystalFindings findings_{};
};

}  // namespace radio
