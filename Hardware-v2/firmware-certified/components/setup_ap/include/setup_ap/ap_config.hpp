// uses-cert: stamp-file GOLD 9A7C-9854-5F38-6CF2
/// @file
/// What the access point is opened with, and the port that gives it.
#pragma once

#include <expected>

#include "setup_ap/ap_passphrase.hpp"
#include "setup_ap/ap_ssid.hpp"
#include "setup_ap/ap_state.hpp"

namespace setup_ap {

/// Name and passphrase of an access point; both are valid by their types.
// uses-cert: stamp GOLD 55CA-2AFD-C3F9-CC04
struct ApConfig {
    /// Network name.
    ApSsid ssid;
    /// WPA2 passphrase.
    ApPassphrase passphrase;
};

/// Source of the configuration of the access point.
// uses-cert: stamp GOLD 549B-3EB9-82D7-1066
class IApConfigSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IApConfigSource() = default;

    /// The configuration of this board; NoSecret when it has none.
    [[nodiscard]] virtual std::expected<ApConfig, ApError> config()
        const = 0;
};

}  // namespace setup_ap
