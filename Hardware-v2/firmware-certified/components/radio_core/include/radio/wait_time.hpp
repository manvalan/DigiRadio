// uses-cert: stamp-file GOLD A0AA-1FDB-FCB7-8D87
/// @file
/// Spans and instants of the radio, so that neither travels as a bare
/// number. Local to the radio until the core time types are merged.
#pragma once

#include <cstdint>

namespace radio {

/// A span of time.
// uses-cert: stamp GOLD D36B-082F-CB30-DF0A
struct WaitMs {
    /// Milliseconds.
    std::uint32_t count;
};

/// An instant, as uptime.
// uses-cert: stamp GOLD 6DC9-0D01-0E75-611F
struct Deadline {
    /// Milliseconds since the boot, as IClockMs reads them.
    std::uint64_t atMs;
};

}  // namespace radio
