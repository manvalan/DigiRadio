// uses-cert: stamp-file GOLD DE82-22A5-33DD-6575
/// @file
/// What the station asks before a new attempt: which network to join.
#pragma once

#include <optional>

#include "boot/wifi_credentials.hpp"

namespace boot {

/// Whether the radio may leave its work to scan for a saved network.
// uses-cert: stamp GOLD 5939-7C2B-5B0E-F5DF
class IScanPermit {
public:
    /// Lets the concrete permit release its resources.
    virtual ~IScanPermit() = default;

    /// False during an update, a load of the sound chip or the switch-off.
    [[nodiscard]] virtual bool scanAllowed() const = 0;
};

/// Looks around before an attempt of the station and names the network.
// uses-cert: stamp GOLD 1613-1D1A-974B-8C9B
class IJoinPlan {
public:
    /// Lets the concrete plan release its resources.
    virtual ~IJoinPlan() = default;

    /// Looks for the saved networks. It may block for the time of the scans.
    virtual void survey() = 0;

    /// What the last survey chose; empty when it chose nothing.
    [[nodiscard]] virtual std::optional<WifiCredentials> choice() const = 0;
};

}  // namespace boot
