// uses-cert: stamp-file GOLD 3AA9-EA40-0ACC-EFBD
/// @file
/// What the wait for the service list of an ensemble says.
#pragma once

#include <cstdint>

namespace radio {

/// What the wait says after a look at the list.
enum class ListWait : std::uint8_t {
    /// The list may still change: look again.
    Waiting,
    /// The list has stayed the same for kServiceListSettle.
    Settled,
    /// kServiceListWait is over: the last list is all there is.
    TimedOut,
};

}  // namespace radio
