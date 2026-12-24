// uses-cert: stamp-file GOLD 9155-A1B5-B8FB-A5A7
/// @file
/// The I2C bus the drivers are built over before the start opens it.

#include "composition/late_i2c_bus.hpp"

#include <expected>

namespace composition {

namespace {

/// What a call returns while no bus is attached.
constexpr auto kNoBus = std::unexpected(platform::PlatformError::Driver);

}  // namespace

// uses-cert: stamp GOLD 43A8-7DAD-B688-7041
void LateI2cBus::attach(platform::II2cBus& bus) noexcept
{
    bus_ = &bus;
}

// uses-cert: stamp GOLD 41B9-2539-F8C3-792C
platform::PlatformStatus LateI2cBus::probe(core::I2cAddress address,
                                           platform::I2cTimeout timeout)
{
    if (bus_ == nullptr) {
        return kNoBus;
    }
    return bus_->probe(address, timeout);
}

// uses-cert: stamp GOLD A5E0-E5C7-8547-3635
platform::PlatformStatus LateI2cBus::write(core::I2cAddress address,
                                           std::span<const std::uint8_t> data,
                                           platform::I2cTimeout timeout)
{
    if (bus_ == nullptr) {
        return kNoBus;
    }
    return bus_->write(address, data, timeout);
}

// uses-cert: stamp GOLD 3F51-5200-86D4-ABE8
platform::PlatformResult<core::Size<core::bytes>> LateI2cBus::read(
    core::I2cAddress address, std::span<std::uint8_t> buffer,
    platform::I2cTimeout timeout)
{
    if (bus_ == nullptr) {
        return kNoBus;
    }
    return bus_->read(address, buffer, timeout);
}

// uses-cert: stamp GOLD 9D7C-C623-088F-6C7E
platform::PlatformResult<core::Size<core::bytes>> LateI2cBus::writeRead(
    const platform::I2cExchange& exchange)
{
    if (bus_ == nullptr) {
        return kNoBus;
    }
    return bus_->writeRead(exchange);
}

}  // namespace composition
