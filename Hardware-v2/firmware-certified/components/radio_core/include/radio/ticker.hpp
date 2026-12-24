// uses-cert: stamp-file GOLD 438D-DD31-91C7-8C37
/// @file
/// Port of what waits for a time.
#pragma once

namespace radio {

/// Looks at the time each time the radio task wakes. Uses no bus.
// uses-cert: stamp GOLD 44DF-AB9A-26D0-9F67
class ITicker {
public:
    /// Lets the concrete ticker release its resources.
    virtual ~ITicker() = default;

    /// Does what has become due.
    virtual void tick() = 0;
};

}  // namespace radio
