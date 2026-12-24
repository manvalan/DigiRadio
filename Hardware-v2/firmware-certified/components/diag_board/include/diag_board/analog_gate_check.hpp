// uses-cert: stamp-file GOLD BCC4-7E45-2073-6783
/// @file
/// Check of bootSafe(), the act that leaves the analog domain off.
#pragma once

#include <cstdint>

#include "diag/reading_cell.hpp"
#include "platform/platform_error.hpp"

namespace diag {

/// Verdict of AnalogGate::bootSafe(), told by the composition once. It is
/// NotRun until then, and it never touches a pin itself.
// uses-cert: stamp GOLD E7B7-FF4B-42DD-0F7D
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
