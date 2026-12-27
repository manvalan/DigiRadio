// uses-cert: stamp-file GOLD 03CB-9B7E-BBD3-EDDB
/// @file
/// The channels a scan job skips because the chip refused a command.
#pragma once

#include <cstddef>

#include "radio/scan_types.hpp"

namespace radio {

/// Counts the channels skipped and the refusals in a row. A refused
/// channel is skipped; kScanFailuresInARow refusals with no channel read
/// between them end the job, and so does a job that read none at all.
// uses-cert: stamp GOLD C934-2367-12B6-D701
class ScanSkips {
public:
    /// A channel was read: the refusals in a row start again.
    void noteRead() noexcept;

    /// The chip refused a command on a channel, which is skipped. Failed at
    /// the limit of refusals in a row, Continue before.
    [[nodiscard]] StepStatus noteRefusal() noexcept;

    /// How the job ends when it would end so: Done turns Failed when
    /// channels were skipped and none was read.
    [[nodiscard]] StepStatus verdict(StepStatus how) const noexcept;

    /// The channels skipped so far.
    [[nodiscard]] std::size_t skipped() const noexcept;

private:
    std::size_t read_ = 0;
    std::size_t skipped_ = 0;
    std::size_t inARow_ = 0;
};

}  // namespace radio
