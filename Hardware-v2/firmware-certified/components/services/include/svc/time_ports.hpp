// uses-cert: stamp-file GOLD 7EBD-E259-3AA5-05B3
/// @file
/// Ports through which samples of the time travel.
#pragma once

#include <expected>
#include <optional>

#include "svc/time_sample.hpp"

namespace svc {

/// Takes samples of the time; it may be called from any task.
// uses-cert: stamp GOLD D746-FDFB-8832-AFD3
class ITimeSink {
public:
    /// Lets the concrete sink release its resources.
    virtual ~ITimeSink() = default;

    /// Takes the sample, or says why it is refused and keeps what it had.
    [[nodiscard]] virtual std::expected<void, SyncRefusal> offer(
        const TimeSample& sample) = 0;
};

/// Keeps the last sample of one origin of the time.
// uses-cert: stamp GOLD AF4A-A2AF-C097-984A
class ITimeSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~ITimeSource() = default;

    /// The last sample, or nothing before the first one.
    [[nodiscard]] virtual std::optional<TimeSample> latest() const = 0;
};

}  // namespace svc
