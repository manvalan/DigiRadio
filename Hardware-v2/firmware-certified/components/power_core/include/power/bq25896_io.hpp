// uses-cert: stamp-file GOLD 502D-8FCE-290E-0CA2
/// @file
/// Access to the registers of the BQ25896, with read back.
#pragma once

#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896_registers.hpp"
#include "power/field_write.hpp"

namespace power {

/// Moves register bytes to and from the charger. A bus failure keeps its
/// own error; a field that does not read back as written fails with Driver.
// uses-cert: stamp GOLD C8B2-D45A-AB8C-18C5
class Bq25896Io {
public:
    /// Uses the bus without talking to the charger yet.
    // uses-cert: stamp GOLD 6F8B-7D5D-4950-E058
    explicit Bq25896Io(platform::II2cBus& bus) noexcept : bus_{bus} {}

    /// Byte of the register.
    [[nodiscard]] platform::PlatformResult<ChargerByte> read(
        ChargerRegister reg);

    /// Sends one byte to the register.
    [[nodiscard]] platform::PlatformStatus write(
        ChargerRegister reg, ChargerByte value);

    /// Reads, changes the field, writes and reads back.
    [[nodiscard]] platform::PlatformStatus update(const FieldWrite& field);

    /// Ok when the register holds the field content.
    [[nodiscard]] platform::PlatformStatus verify(const FieldWrite& field);

private:
    platform::II2cBus& bus_;
};

}  // namespace power
