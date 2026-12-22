// uses-cert: stamp-file GOLD EE12-F9F2-3FC2-B038
/// @file
/// Rules that let a sample of the time replace the one in use.
#pragma once

#include <expected>
#include <optional>

#include "svc/time_sample.hpp"

namespace svc {

/// The sources rank network, DAB, app, retained; a worse one takes over
/// only when the one in use has been silent for too long.
// uses-cert: stamp GOLD 4F83-2CA8-C834-9BEC
class SyncPolicy {
public:
    /// Whether the incoming sample replaces the current one, and why not.
    [[nodiscard]] static std::expected<void, SyncRefusal> verdict(
        const std::optional<TimeSample>& current,
        const TimeSample& incoming);

private:
    /// Whether the time is outside the years the radio can live in.
    [[nodiscard]] static bool implausible(const TimeSample& sample);

    /// Whether the same source already gave a sample as recent.
    [[nodiscard]] static bool outdated(const TimeSample& current,
                                       const TimeSample& incoming);

    /// Whether the current sample is too old when the incoming is taken.
    [[nodiscard]] static bool expired(const TimeSample& current,
                                      const TimeSample& incoming);
};

}  // namespace svc
