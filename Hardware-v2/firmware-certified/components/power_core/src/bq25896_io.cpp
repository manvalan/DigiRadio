// uses-cert: stamp-file GOLD 8D9E-CD0E-4D95-7116
/// @file
/// Register transfers of the BQ25896.
#include "power/bq25896_io.hpp"

#include <array>
#include <cstdint>

#include "platform/board_constants.hpp"
#include "platform/bus_constants.hpp"
#include "platform/byte_count.hpp"

namespace power {

namespace {

/// Time limit of every transfer with the charger.
constexpr platform::I2cTimeout kTimeout = platform::kI2cDefaultTimeout;

}  // namespace

// uses-cert: stamp GOLD DBE0-EBE3-0641-F1A1
platform::PlatformResult<ChargerByte> Bq25896Io::read(ChargerRegister reg)
{
    const std::array<std::uint8_t, 1> request{reg.value()};
    std::array<std::uint8_t, 1> reply{};
    const auto count = bus_.writeRead(
        {platform::kAddrBq25896, request, reply, kTimeout});
    if (!count.has_value()) {
        return std::unexpected(count.error());
    }
    if (*count != platform::byteCount(reply.size())) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return ChargerByte{reply.front()};
}

// uses-cert: stamp GOLD 02A1-8C62-2AFD-E697
platform::PlatformStatus Bq25896Io::write(
    ChargerRegister reg, ChargerByte value)
{
    const std::array<std::uint8_t, 2> data{reg.value(), value.value()};
    return bus_.write(platform::kAddrBq25896, data, kTimeout);
}

// uses-cert: stamp GOLD 3DC9-ECA2-80EB-F8A1
platform::PlatformStatus Bq25896Io::update(const FieldWrite& field)
{
    const auto old = read(field.reg());
    if (!old.has_value()) {
        return std::unexpected(old.error());
    }
    const auto changed = static_cast<std::uint8_t>(
        (old->value() & ~field.mask().value()) | field.content().value());
    const platform::PlatformStatus sent =
        write(field.reg(), ChargerByte{changed});
    if (!sent.has_value()) {
        return sent;
    }
    return verify(field);
}

// uses-cert: stamp GOLD 533E-5D4F-25B5-4E9B
platform::PlatformStatus Bq25896Io::verify(const FieldWrite& field)
{
    const auto actual = read(field.reg());
    if (!actual.has_value()) {
        return std::unexpected(actual.error());
    }
    if ((actual->value() & field.mask().value()) != field.content().value()) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return {};
}

}  // namespace power
