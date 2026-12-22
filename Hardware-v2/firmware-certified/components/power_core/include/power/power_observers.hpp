// uses-cert: stamp-file GOLD 4563-9FF5-6F54-41FB
/// @file
/// Ports told about every real reading of the charger and of the gauge.
#pragma once

#include <cstdint>

#include "platform/platform_error.hpp"
#include "power/charger_status.hpp"
#include "power/max17048.hpp"

namespace power {

/// Is told what each real reading of the charger gave.
// uses-cert: stamp GOLD 10B7-2F1D-DF48-2123
class IChargerObserver {
public:
    /// Lets the concrete observer release its resources.
    virtual ~IChargerObserver() = default;

    /// The status or the error, read at the given uptime.
    virtual void onStatus(
        const platform::PlatformResult<ChargerStatus>& status,
        std::uint32_t nowMs) = 0;
};

/// Is told what each real reading of the gauge gave.
// uses-cert: stamp GOLD BA9A-5EA1-6301-5A6F
class IGaugeObserver {
public:
    /// Lets the concrete observer release its resources.
    virtual ~IGaugeObserver() = default;

    /// The reading or the error, read at the given uptime.
    virtual void onReading(
        const platform::PlatformResult<GaugeReading>& reading,
        std::uint32_t nowMs) = 0;
};

/// Who is told; a null member is nobody. Both must outlive the monitor.
// uses-cert: stamp GOLD 64E0-628D-7F21-6FDB
struct PowerObservers {
    /// Told the charger readings.
    IChargerObserver* charger = nullptr;
    /// Told the gauge readings.
    IGaugeObserver* gauge = nullptr;
};

}  // namespace power
