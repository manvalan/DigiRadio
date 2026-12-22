// uses-cert: stamp-file GOLD 4623-C0FA-691A-17B5
/// @file
/// The I2C bus the drivers are built over before the start opens it.

#include "composition/late_i2c_bus.hpp"

#include <expected>

namespace composition {

namespace {

/// What a call returns while no bus is attached.
constexpr auto kNoBus = std::unexpected(platform::PlatformError::Driver);

}  // namespace

// uses-cert: stamp GOLD E85D-C1A7-BC6C-C209
void LateI2cBus::attach(platform::II2cBus& bus) noexcept
{
    bus_ = &bus;
}

// uses-cert: stamp GOLD 1CDA-518B-6A8D-A090
platform::PlatformStatus LateI2cBus::probe(std::uint8_t address,
                                           platform::I2cTiming timing)
{
    if (bus_ == nullptr) {
        return kNoBus;
    }
    return bus_->probe(address, timing);
}

// uses-cert: stamp GOLD BD30-6964-0185-F800
platform::PlatformStatus LateI2cBus::write(std::uint8_t address,
                                           std::span<const std::uint8_t> data,
                                           platform::I2cTiming timing)
{
    if (bus_ == nullptr) {
        return kNoBus;
    }
    return bus_->write(address, data, timing);
}

// uses-cert: stamp GOLD 5A10-F765-C459-1ED6
platform::PlatformResult<std::size_t> LateI2cBus::read(
    std::uint8_t address, std::span<std::uint8_t> buffer,
    platform::I2cTiming timing)
{
    if (bus_ == nullptr) {
        return kNoBus;
    }
    return bus_->read(address, buffer, timing);
}

// uses-cert: stamp GOLD 971B-B447-09A8-7854
platform::PlatformResult<std::size_t> LateI2cBus::writeRead(
    const platform::I2cExchange& exchange)
{
    if (bus_ == nullptr) {
        return kNoBus;
    }
    return bus_->writeRead(exchange);
}

}  // namespace composition
