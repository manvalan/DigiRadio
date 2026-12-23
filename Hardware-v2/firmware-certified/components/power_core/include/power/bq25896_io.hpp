// uses-cert: stamp-file GOLD F7E4-5E0F-8833-8131
/// @file
/// Access to the registers of the BQ25896, with read back.
#pragma once

#include <optional>

#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896_registers.hpp"
#include "power/field_write.hpp"

namespace power {

/// Moves register bytes to and from the charger. A bus failure keeps its
/// own error; a field that does not read back as written fails with Driver.
/// Nothing is written until REG14 has named a BQ25896.
// uses-cert: stamp GOLD B2E4-8CED-2EA8-3D81
class Bq25896Io {
public:
    /// Uses the bus without talking to the charger yet.
    // uses-cert: stamp GOLD 6F8B-7D5D-4950-E058
    explicit Bq25896Io(platform::II2cBus& bus) noexcept : bus_{bus} {}

    /// Byte of the register.
    [[nodiscard]] platform::PlatformResult<ChargerByte> read(
        ChargerRegister reg);

    /// Ok when REG14 names a BQ25896, WrongDevice when it names another
    /// part. REG14 is read until one read succeeds; its answer is kept. A
    /// failed read is its own error and is tried again on the next call.
    [[nodiscard]] platform::PlatformStatus confirmIdentity();

    /// Sends one byte to the register, only to a confirmed BQ25896.
    [[nodiscard]] platform::PlatformStatus write(
        ChargerRegister reg, ChargerByte value);

    /// Reads, changes the field, writes and reads back.
    [[nodiscard]] platform::PlatformStatus update(const FieldWrite& field);

    /// Ok when the register holds the field content.
    [[nodiscard]] platform::PlatformStatus verify(const FieldWrite& field);

private:
    platform::II2cBus& bus_;
    std::optional<PartNumber> part_{};
};

}  // namespace power
