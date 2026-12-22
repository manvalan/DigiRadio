// uses-cert: stamp-file GOLD 15DF-3336-22DB-601B
/// @file
/// The I2C bus the drivers are built over before the start opens it.
#pragma once

#include "platform/i2c_bus.hpp"

namespace composition {

/// Stands for the I2C bus until the start step opens the real one. The
/// drivers are built over it with the board, without I/O; each call goes
/// to the attached bus, or fails with Driver while none is attached.
/// attach() runs in the start, before any task uses the drivers.
// uses-cert: stamp GOLD 7CAF-5F46-EBD5-9669
class LateI2cBus final : public platform::II2cBus {
public:
    /// Sends every later call to the bus; it must outlive this one.
    void attach(platform::II2cBus& bus) noexcept;

    /// Probe on the attached bus, Driver without one.
    [[nodiscard]] platform::PlatformStatus probe(
        core::I2cAddress address, platform::I2cTimeout timeout) override;

    /// Write on the attached bus, Driver without one.
    [[nodiscard]] platform::PlatformStatus write(
        core::I2cAddress address, std::span<const std::uint8_t> data,
        platform::I2cTimeout timeout) override;

    /// Read on the attached bus, Driver without one.
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> read(
        core::I2cAddress address, std::span<std::uint8_t> buffer,
        platform::I2cTimeout timeout) override;

    /// Exchange on the attached bus, Driver without one.
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> writeRead(
        const platform::I2cExchange& exchange) override;

private:
    platform::II2cBus* bus_ = nullptr;
};

}  // namespace composition
