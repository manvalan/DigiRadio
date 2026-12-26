// uses-cert: stamp-file GOLD EF89-0ACA-822F-5343
/// @file
/// What to do with a network start that failed: leave for the safe image
/// while the image is on trial, else, or with no safe image to leave for,
/// stay and retry, ever more rarely.
#pragma once

#include <cstdint>
#include <optional>

#include "boot/network_stack_status.hpp"
#include "boot/no_access_path_policy.hpp"
#include "core/point.hpp"

namespace boot {

/// What the policy asks for.
enum class StackVerdict : std::uint8_t {
    /// Leave for the safe image; only for an image on trial.
    GoToSafe,
    /// Stay in this image and try again after the delay.
    RetryLater,
    /// Nothing has failed, or the last attempt succeeded.
    Started,
};

/// The delay starts at kStackRetryFirst, doubles at each failure and stops
/// growing at kStackRetryLongest. The attempts have no limit.
// uses-cert: stamp GOLD AC02-291E-05F4-16A2
class StackRetryPolicy {
public:
    /// Takes a failed start of an image of the given trust. The instant of
    /// the next attempt is set by schedule().
    void onFailure(ImageTrust trust) noexcept;

    /// Takes the place of a GoToSafe that found no safe image: the verdict
    /// becomes RetryLater, with the attempts and the delay as they are. Any
    /// other verdict stays.
    void stayWithoutSafe() noexcept;

    /// Counts the delay from the given instant, unless already counting.
    void schedule(core::Instant<core::ms> now) noexcept;

    /// Takes a start that succeeded: the next failure waits the first delay.
    void onSuccess() noexcept;

    /// Whether the scheduled instant of a retry has come.
    [[nodiscard]] bool due(core::Instant<core::ms> now) const noexcept;

    /// The decision reached so far.
    [[nodiscard]] StackVerdict verdict() const noexcept;

    /// Failed starts so far; a success does not clear them.
    [[nodiscard]] StackAttempts attempts() const noexcept;

private:
    core::Delay<core::ms> delay_{0};
    std::optional<core::Instant<core::ms>> next_{};
    StackAttempts attempts_{};
    StackVerdict verdict_ = StackVerdict::Started;
};

}  // namespace boot
