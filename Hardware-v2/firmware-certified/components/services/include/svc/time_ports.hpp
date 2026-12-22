// uses-cert: stamp-file GOLD 7B8A-A251-B1AC-70A6
/// @file
/// Ports through which samples of the time travel.
#pragma once

#include <expected>
#include <optional>

#include "svc/time_sample.hpp"

namespace svc {

/// Takes samples of the time; it may be called from any task.
// uses-cert: stamp GOLD 505A-4AA0-2558-09F1
class ITimeSink {
public:
    /// Lets the concrete sink release its resources.
    virtual ~ITimeSink() = default;

    /// Takes the sample, or says why it is refused and keeps what it had.
    [[nodiscard]] virtual std::expected<void, SyncRefusal> offer(
        const TimeSample& sample) = 0;
};

/// Keeps the last sample of one origin of the time.
// uses-cert: stamp GOLD 8D62-62E5-F2FB-0666
class ITimeSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~ITimeSource() = default;

    /// The last sample, or nothing before the first one.
    [[nodiscard]] virtual std::optional<TimeSample> latest() const = 0;
};

}  // namespace svc
