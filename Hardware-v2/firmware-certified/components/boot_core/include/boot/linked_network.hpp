// uses-cert: stamp-file GOLD AB13-999C-0752-5F1A
/// @file
/// Interface that tells which network the station is associated with.
#pragma once

#include "boot/wifi_credentials.hpp"

namespace boot {

/// The network the driver is associated with, whatever it was last told to
/// join.
// uses-cert: stamp GOLD BCB4-4587-3F70-91C5
class ILinkedNetwork {
public:
    /// Lets the concrete source release its resources.
    virtual ~ILinkedNetwork() = default;

    /// True when the station is associated with an access point that has the
    /// network name of the credentials. A query only.
    [[nodiscard]] virtual bool carries(
        const WifiCredentials& credentials) const = 0;
};

}  // namespace boot
