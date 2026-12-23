// uses-cert: stamp-file GOLD 5A38-29FA-0F16-5E9F
/// @file
/// The I2C bus the drivers are built over before the start opens it.

#include "composition/late_i2c_bus.hpp"

#include <expected>

namespace composition {

namespace {

/// What a call returns while no bus is attached.
constexpr auto kNoBus = std::unexpected(platform::PlatformError::Driver);

}  // namespace

// uses-cert: stamp GOLD 778D-2FC7-70AE-4801
void LateI2cBus::attach(platform::II2cBus& bus) noexcept
{
    bus_ = &bus;
}

// uses-cert: stamp GOLD 4291-24DF-CFE3-719D
platform::PlatformStatus LateI2cBus::probe(core::I2cAddress address,
                                           platform::I2cTimeout timeout)
{
    if (bus_ == nullptr) {
        return kNoBus;
    }
    return bus_->probe(address, timeout);
}

// uses-cert: stamp GOLD 17E9-C1F6-93A6-0E33
platform::PlatformStatus LateI2cBus::write(core::I2cAddress address,
                                           std::span<const std::uint8_t> data,
                                           platform::I2cTimeout timeout)
{
    if (bus_ == nullptr) {
        return kNoBus;
    }
    return bus_->write(address, data, timeout);
}

// uses-cert: stamp GOLD A500-8F6E-BADC-8C6C
platform::PlatformResult<core::Size<core::bytes>> LateI2cBus::read(
    core::I2cAddress address, std::span<std::uint8_t> buffer,
    platform::I2cTimeout timeout)
{
    if (bus_ == nullptr) {
        return kNoBus;
    }
    return bus_->read(address, buffer, timeout);
}

// uses-cert: stamp GOLD 9A69-436B-CCB5-5553
platform::PlatformResult<core::Size<core::bytes>> LateI2cBus::writeRead(
    const platform::I2cExchange& exchange)
{
    if (bus_ == nullptr) {
        return kNoBus;
    }
    return bus_->writeRead(exchange);
}

}  // namespace composition
