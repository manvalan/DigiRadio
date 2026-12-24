// uses-cert: stamp-file GOLD 380E-3814-945A-3062
/// @file
/// Register transfers of the MAX17048.
#include "power/max17048_register_io.hpp"

#include <array>
#include <cstdint>

#include "platform/board_constants.hpp"
#include "platform/bus_constants.hpp"
#include "platform/byte_count.hpp"

namespace power {

namespace {

/// Time limit of every transfer with the gauge.
constexpr platform::I2cTimeout kTimeout = platform::kI2cDefaultTimeout;

}  // namespace

// uses-cert: stamp GOLD F9BA-3DD0-C682-4A10
platform::PlatformStatus Max17048RegisterIo::probe()
{
    return bus_.probe(platform::kAddrMax17048, kTimeout);
}

// uses-cert: stamp GOLD 919C-A489-57D3-D97E
platform::PlatformResult<GaugeWord> Max17048RegisterIo::read(
    GaugeRegister reg)
{
    const std::array<std::uint8_t, 1> request{reg.value()};
    std::array<std::uint8_t, kGaugeWordBytes> reply{};
    const auto count = bus_.writeRead(
        {platform::kAddrMax17048, request, reply, kTimeout});
    if (!count.has_value()) {
        return std::unexpected(count.error());
    }
    if (*count != platform::byteCount(reply.size())) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return GaugeWord{static_cast<std::uint16_t>(
        (reply.front() << kGaugeHighByteShift) | reply.back())};
}

// uses-cert: stamp GOLD 3FD0-4A15-80EB-568B
platform::PlatformStatus Max17048RegisterIo::write(
    GaugeRegister reg, GaugeWord value)
{
    const std::array<std::uint8_t, kGaugeWordBytes + 1> data{
        reg.value(),
        static_cast<std::uint8_t>(value.value() >> kGaugeHighByteShift),
        static_cast<std::uint8_t>(value.value() & kGaugeLowByteMask)};
    return bus_.write(platform::kAddrMax17048, data, kTimeout);
}

// uses-cert: stamp GOLD D285-B20D-1529-2760
platform::PlatformStatus Max17048RegisterIo::update(
    GaugeRegister reg, GaugeWord value, GaugeWord checked)
{
    const platform::PlatformStatus sent = write(reg, value);
    if (!sent.has_value()) {
        return sent;
    }
    const auto back = read(reg);
    if (!back.has_value()) {
        return std::unexpected(back.error());
    }
    if ((back->value() & checked.value()) !=
        (value.value() & checked.value())) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return {};
}

}  // namespace power
