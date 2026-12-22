// uses-cert: stamp-file GOLD 1D65-D3DB-630A-E451
/// @file
/// Access to the registers of the BQ25896, with read back.
#pragma once

#include <atomic>
#include <cstdint>

#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896_registers.hpp"
#include "power/field_write.hpp"

namespace power {

/// What REG14 has said about the part at the charger's address.
enum class ChargerIdentity : std::uint8_t {
    /// REG14 has not been read with success.
    Unread,
    /// REG14 named a BQ25896.
    Confirmed,
    /// REG14 named another part.
    OtherPart,
};

/// Moves register bytes to and from the charger. A bus failure keeps its
/// own error; a field that does not read back as written fails with Driver.
/// Nothing is written until REG14 has named a BQ25896.
// uses-cert: stamp GOLD 3A7A-223E-E32D-2BA9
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

    /// What the reads of REG14 have said so far. It talks to no chip and
    /// may be called from any task.
    // uses-cert: stamp GOLD 5499-8B37-1EC6-FBB9
    [[nodiscard]] ChargerIdentity identity() const noexcept
    {
        return identity_.load();
    }

    /// Sends one byte to the register, only to a confirmed BQ25896.
    [[nodiscard]] platform::PlatformStatus write(
        ChargerRegister reg, ChargerByte value);

    /// Reads, changes the field, writes and reads back.
    [[nodiscard]] platform::PlatformStatus update(const FieldWrite& field);

    /// Ok when the register holds the field content.
    [[nodiscard]] platform::PlatformStatus verify(const FieldWrite& field);

private:
    platform::II2cBus& bus_;
    std::atomic<ChargerIdentity> identity_{ChargerIdentity::Unread};
};

}  // namespace power
