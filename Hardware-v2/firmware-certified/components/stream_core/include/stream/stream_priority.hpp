// uses-cert: stamp-file GOLD 58A0-8EBA-410A-C5DB
/// @file
/// The phone comes before the web radio.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"

namespace stream {

/// Where the web radio stands towards the phone.
enum class PriorityVerdict : std::uint8_t {
    /// No phone: the web radio may play.
    WebRadioFree,
    /// The phone waits: the web radio must stop now.
    WebRadioMustYield,
    /// kYieldLimit passed and the web radio still holds the output.
    WebRadioOverdue,
    /// The web radio let go; it may not come back before the phone ends.
    WebRadioYielded,
};

/// The precedence of the phone over the web radio.
// uses-cert: stamp GOLD 2315-567D-AACC-8C3B
class StreamPriority {
public:
    /// A session of the phone began at this instant.
    void phoneStarted(core::Instant<core::ms> now) noexcept;

    /// The web radio let go of the output.
    void webRadioYielded() noexcept;

    /// The session of the phone is over.
    void phoneEnded() noexcept;

    /// What holds at this instant.
    [[nodiscard]] PriorityVerdict verdict(
        core::Instant<core::ms> now) const noexcept;

private:
    std::optional<core::Instant<core::ms>> phoneSince_;
    bool yielded_ = false;
};

}  // namespace stream
