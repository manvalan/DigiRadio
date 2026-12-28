// uses-cert: stamp-file GOLD 2581-1BEA-C7DB-B882
/// @file
/// The channels a scan job skips because the chip refused a command.
#pragma once

#include <cstddef>
#include <optional>

#include "radio/scan_types.hpp"

namespace radio {

/// Whether the error leaves the chip out of reach (ChipMute, Bus): no
/// channel is skipped after it, the job ends at once.
[[nodiscard]] bool isOutOfReach(RadioError error) noexcept;

/// Counts the channels skipped and the refusals in a row. A refused
/// channel is skipped; kScanFailuresInARow refusals with no channel read
/// between them end the job, and so does a job that read none at all.
// uses-cert: stamp GOLD EEBD-89C5-90B7-29AA
class ScanSkips {
public:
    /// A channel was read: the refusals in a row start again.
    void noteRead() noexcept;

    /// The chip refused a command on a channel, which is skipped; it is
    /// the last fault. Failed at the limit of refusals in a row, Continue
    /// before.
    [[nodiscard]] StepStatus noteRefusal(const ScanFault& fault) noexcept;

    /// How the job ends when it would end so: Done turns Failed when
    /// channels were skipped and none was read.
    [[nodiscard]] StepStatus verdict(StepStatus how) const noexcept;

    /// The channels skipped so far.
    [[nodiscard]] std::size_t skipped() const noexcept;

    /// The last refusal, if any.
    [[nodiscard]] std::optional<ScanFault> lastFault() const noexcept;

private:
    std::size_t read_ = 0;
    std::size_t skipped_ = 0;
    std::size_t inARow_ = 0;
    std::optional<ScanFault> last_{};
};

}  // namespace radio
