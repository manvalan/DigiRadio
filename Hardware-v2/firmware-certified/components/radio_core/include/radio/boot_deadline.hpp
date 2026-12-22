// uses-cert: stamp-file GOLD 14A2-BB97-3F2C-FC91
/// @file
/// Time limit of one boot.
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// Starts when it is built and says when the boot has lasted too long.
// uses-cert: stamp GOLD FD6C-A2AD-BFCB-C55A
class BootDeadline {
public:
    /// The clock must outlive the deadline.
    explicit BootDeadline(const core::IMonotonicClock& clock) noexcept;

    /// Milliseconds since it was built.
    [[nodiscard]] core::Delay<core::ms> elapsed() const;

    /// Timeout once more than kBootTimeout has passed.
    [[nodiscard]] RadioStatus inTime() const;

private:
    const core::IMonotonicClock& clock_;
    core::Instant<core::ms> start_;
};

}  // namespace radio
