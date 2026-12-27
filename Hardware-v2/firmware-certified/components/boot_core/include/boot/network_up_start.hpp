// uses-cert: stamp-file GOLD A80A-DE2E-D531-01F7
/// @file
/// Port of what starts once the network stack is up: the Wi-Fi task, then
/// the application server.
#pragma once

#include <cstdint>

namespace boot {

/// Whether the setup access point may open once the Wi-Fi task runs.
enum class SetupAccess : std::uint8_t {
    /// The task wakes the access point.
    Allowed,
    /// The access point stays dormant: the minimal mode, which has no API.
    Dormant,
};

/// Starts the Wi-Fi task, then the application server, each at most once. A
/// later call only starts an application server that has not started yet.
// uses-cert: stamp GOLD EF1D-447B-BE20-1EE7
class INetworkUpStart {
public:
    /// Lets the concrete starter release its resources.
    virtual ~INetworkUpStart() = default;

    /// Starts them, with the access point as given.
    virtual void start(SetupAccess access) = 0;
};

}  // namespace boot
