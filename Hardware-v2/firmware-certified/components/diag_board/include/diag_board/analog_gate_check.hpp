// uses-cert: stamp-file GOLD EBFD-8B47-8B1C-F1B7
/// @file
/// Check of bootSafe(), the act that leaves the analog domain off.
#pragma once

#include <cstdint>

#include "diag/reading_cell.hpp"
#include "platform/platform_error.hpp"

namespace diag {

/// Verdict of AnalogGate::bootSafe(), told by the composition once. It is
/// NotRun until then, and it never touches a pin itself.
// uses-cert: stamp GOLD F876-8C11-82E6-9747
class AnalogGateCheck final : public IDiagCheck {
public:
    /// Records the outcome of bootSafe(), taken at the given uptime.
    void onBootSafe(const platform::PlatformStatus& outcome,
                    std::uint32_t nowMs);

    /// The cached verdict.
    [[nodiscard]] Reading read() const override;

private:
    ReadingCell cell_;
};

}  // namespace diag
