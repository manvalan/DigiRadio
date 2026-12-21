// uses-cert: stamp-file GOLD B76B-A4E8-D7A8-565B
/// @file
/// Work that a task does once per period, given the uptime of the period.
#pragma once

#include <cstdint>

namespace boot {

/// A piece of work driven by a periodic task: the task calls it once per
/// period with the uptime, and the work decides alone whether anything is due.
// uses-cert: stamp GOLD 7EFB-77BE-C865-33DE
class IPeriodic {
public:
    /// Lets the concrete work release its resources.
    virtual ~IPeriodic() = default;

    /// Does what is due at the given uptime, in milliseconds.
    virtual void tick(std::uint32_t nowMs) = 0;
};

}  // namespace boot
