// uses-cert: stamp-file GOLD E07E-C53D-F27E-4FA2
/// @file
/// What the station asks before a new attempt: which network to join.
#pragma once

#include <optional>

#include "boot/join_failure.hpp"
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
// uses-cert: stamp GOLD F40A-749C-20AD-A5FA
class IJoinPlan {
public:
    /// Lets the concrete plan release its resources.
    virtual ~IJoinPlan() = default;

    /// Told before a survey when the last join failed.
    virtual void noteFailure(const JoinFailure& failure) = 0;

    /// Looks for the saved networks. It may block for the time of the scans.
    virtual void survey() = 0;

    /// What the last survey chose; empty when it chose nothing.
    [[nodiscard]] virtual std::optional<WifiCredentials> choice() const = 0;
};

}  // namespace boot
