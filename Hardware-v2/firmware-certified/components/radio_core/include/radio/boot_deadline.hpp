// uses-cert: stamp-file GOLD 6D96-0FFE-F8A0-6944
/// @file
/// Time limit of one boot.
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// Starts when it is built and says when the boot has lasted too long.
// uses-cert: stamp GOLD 8BBA-8AAC-A421-7952
class BootDeadline {
public:
    /// The clock must outlive the deadline.
    explicit BootDeadline(const IClockMs& clock) noexcept;

    /// Milliseconds since it was built.
    [[nodiscard]] std::uint64_t elapsedMs() const;

    /// Timeout once more than kBootTimeoutMs have passed.
    [[nodiscard]] RadioStatus inTime() const;

private:
    const IClockMs& clock_;
    std::uint64_t startMs_;
};

}  // namespace radio
