// uses-cert: stamp-file GOLD 3602-FB3A-0092-8A11
/// @file
/// The I2C bus the drivers are built over before the start opens it.
#pragma once

#include "platform/i2c_bus.hpp"

namespace composition {

/// Stands for the I2C bus until the start step opens the real one. The
/// drivers are built over it with the board, without I/O; each call goes
/// to the attached bus, or fails with Driver while none is attached.
/// attach() runs in the start, before any task uses the drivers.
// uses-cert: stamp GOLD 483E-A904-6AB5-F51C
class LateI2cBus final : public platform::II2cBus {
public:
    /// Sends every later call to the bus; it must outlive this one.
    void attach(platform::II2cBus& bus) noexcept;

    /// Probe on the attached bus, Driver without one.
    [[nodiscard]] platform::PlatformStatus probe(
        std::uint8_t address, platform::I2cTiming timing) override;

    /// Write on the attached bus, Driver without one.
    [[nodiscard]] platform::PlatformStatus write(
        std::uint8_t address, std::span<const std::uint8_t> data,
        platform::I2cTiming timing) override;

    /// Read on the attached bus, Driver without one.
    [[nodiscard]] platform::PlatformResult<std::size_t> read(
        std::uint8_t address, std::span<std::uint8_t> buffer,
        platform::I2cTiming timing) override;

    /// Exchange on the attached bus, Driver without one.
    [[nodiscard]] platform::PlatformResult<std::size_t> writeRead(
        const platform::I2cExchange& exchange) override;

private:
    platform::II2cBus* bus_ = nullptr;
};

}  // namespace composition
