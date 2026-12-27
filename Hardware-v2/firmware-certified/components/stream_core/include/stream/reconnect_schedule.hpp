// uses-cert: stamp-file GOLD 8FF6-2B49-83D7-A1E6
/// @file
/// When the web radio tries again after a failure.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "core/point.hpp"
#include "stream/stream_names.hpp"

namespace stream {

/// Whether only a command can try again after this error.
[[nodiscard]] bool isFirm(StreamError error) noexcept;

/// What the schedule says at an instant.
enum class RetryVerdict : std::uint8_t { Wait, Retry };

/// The waits of kReconnectBackoff, kUnsupportedPause for a format that
/// cannot be played, nothing after a firm error until a command. The
/// backoff starts over after kSteadySound of sound without a break.
// uses-cert: stamp GOLD 58C2-0F10-9495-6E0B
class ReconnectSchedule {
public:
    /// The sound is on at this instant.
    void sounding(core::Instant<core::ms> now) noexcept;

    /// The sound stopped at this instant.
    void silent(core::Instant<core::ms> now) noexcept;

    /// An attempt failed at this instant: plans the next one.
    void fail(StreamError reason, core::Instant<core::ms> now) noexcept;

    /// The planned attempt has started.
    void attempted() noexcept;

    /// A command: forgets the failures.
    void forget() noexcept;

    /// Whether the planned attempt is due at this instant.
    [[nodiscard]] RetryVerdict verdict(
        core::Instant<core::ms> now) const noexcept;

private:
    std::size_t step_ = 0;
    std::optional<core::Instant<core::ms>> soundSince_;
    std::optional<core::Instant<core::ms>> retryAt_;
    bool stopped_ = false;
};

}  // namespace stream
