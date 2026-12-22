// uses-cert: stamp-file GOLD EC75-D16C-BD29-18AF
/// @file
/// The FM scan in two passes: the stations, then their names.
#pragma once

#include <cstdint>

#include "radio/fm_hit_job.hpp"
#include "radio/fm_name_job.hpp"

namespace radio {

/// Collects the stations, then reads their names.
// uses-cert: stamp GOLD BBAF-9FD1-C495-B171
class FmScanJob final : public IScanJob {
public:
    /// The context must outlive the job.
    FmScanJob(const ScanContext& context, const ScanRequest& request) noexcept;

    /// See the interface.
    [[nodiscard]] StepStatus step() override;

    /// See the interface.
    void abort() noexcept override;

    /// See the interface.
    [[nodiscard]] ScanTally tally() const noexcept override;

private:
    /// The pass under way.
    enum class Pass : std::uint8_t { Stations, Names };

    /// Gives the first pass a turn and moves on when it is done.
    [[nodiscard]] StepStatus collect();

    FmHitJob hits_;
    FmNameJob names_;
    Pass pass_ = Pass::Stations;
};

}  // namespace radio
