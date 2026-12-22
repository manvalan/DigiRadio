// uses-cert: stamp-file GOLD C86B-A00F-16ED-AB7C
/// @file
/// Port of what waits for a time.
#pragma once

namespace radio {

/// Looks at the time each time the radio task wakes. Uses no bus.
// uses-cert: stamp GOLD A457-6456-5387-4A01
class ITicker {
public:
    /// Lets the concrete ticker release its resources.
    virtual ~ITicker() = default;

    /// Does what has become due.
    virtual void tick() = 0;
};

}  // namespace radio
