// uses-cert: stamp-file GOLD 6720-E3A7-178C-0C81
/// @file
/// The ports of the battery shutdown: the charger, the trace kept across
/// the shutdown and the trial of the image.
#pragma once

#include <optional>

#include "platform/platform_error.hpp"
#include "power/charger_measurements.hpp"
#include "power/ship_mode.hpp"

namespace power {

/// The shutdown bits of the charger. Every write is read back: a value
/// that does not read as written is an error, and nothing else is written.
// uses-cert: stamp GOLD F9A1-53EB-6458-12EF
class IShipControl {
public:
    /// Lets the concrete charger release its resources.
    virtual ~IShipControl() = default;

    /// VBUS_GD, read now.
    [[nodiscard]] virtual platform::PlatformResult<VbusPresence>
    readInput() = 0;

    /// Sets BATFET_DLY for this delay.
    [[nodiscard]] virtual platform::PlatformStatus armDelay(
        ShipDelay delay) = 0;

    /// Sets BATFET_DIS: the battery is cut once the delay is over.
    [[nodiscard]] virtual platform::PlatformStatus disableBatfet() = 0;

    /// Clears BATFET_DIS.
    [[nodiscard]] virtual platform::PlatformStatus enableBatfet() = 0;

    /// REG09 as it reads now.
    [[nodiscard]] virtual platform::PlatformResult<ShipBits>
    readShipBits() = 0;

protected:
    /// Only concrete chargers are built; one is not copied.
    IShipControl() = default;
    IShipControl(const IShipControl&) = delete;
    IShipControl& operator=(const IShipControl&) = delete;
};

/// The trace of the last shutdown, kept across it.
// uses-cert: stamp GOLD 1420-D2A5-834A-7EF4
class IShutdownTrace {
public:
    /// Lets the concrete store release its resources.
    virtual ~IShutdownTrace() = default;

    /// Keeps the trace in place of the one before: one write.
    [[nodiscard]] virtual platform::PlatformStatus record(
        const ShutdownTrace& trace) = 0;

    /// The trace kept; nothing when there is none or it does not read.
    [[nodiscard]] virtual std::optional<ShutdownTrace> last() const = 0;

protected:
    /// Only concrete stores are built; one is not copied.
    IShutdownTrace() = default;
    IShutdownTrace(const IShutdownTrace&) = delete;
    IShutdownTrace& operator=(const IShutdownTrace&) = delete;
};

/// Whether the running image is still on trial. A query only.
// uses-cert: stamp GOLD 2751-B519-4063-E51A
class IImageTrial {
public:
    /// Lets the concrete source release its resources.
    virtual ~IImageTrial() = default;

    /// True while the running image is not confirmed.
    [[nodiscard]] virtual bool onTrial() const = 0;

protected:
    /// Only concrete sources are built; one is not copied.
    IImageTrial() = default;
    IImageTrial(const IImageTrial&) = delete;
    IImageTrial& operator=(const IImageTrial&) = delete;
};

}  // namespace power
