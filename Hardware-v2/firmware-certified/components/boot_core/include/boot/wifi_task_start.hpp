// uses-cert: stamp-file GOLD E4F4-3D73-BC4A-FFC9
/// @file
/// Port that starts the Wi-Fi task once the network stack is up.
#pragma once

#include <cstdint>

namespace boot {

/// Whether the setup access point may open once the task runs.
enum class SetupAccess : std::uint8_t {
    /// The task wakes the access point.
    Allowed,
    /// The access point stays dormant: the minimal mode, which has no API.
    Dormant,
};

/// Starts the Wi-Fi task. It is started once: a later call does nothing.
// uses-cert: stamp GOLD 258C-E1A6-7205-B9F0
class IWifiTaskStart {
public:
    /// Lets the concrete starter release its resources.
    virtual ~IWifiTaskStart() = default;

    /// Starts the task, with the access point as given.
    virtual void start(SetupAccess access) = 0;
};

}  // namespace boot
