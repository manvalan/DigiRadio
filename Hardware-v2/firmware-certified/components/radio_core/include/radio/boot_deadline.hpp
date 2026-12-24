// uses-cert: stamp-file GOLD CE3A-C9A1-6332-1900
/// @file
/// Time limit of one boot.
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// Starts when it is built and says when the boot has lasted too long.
// uses-cert: stamp GOLD D389-5F2E-E36D-836C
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
