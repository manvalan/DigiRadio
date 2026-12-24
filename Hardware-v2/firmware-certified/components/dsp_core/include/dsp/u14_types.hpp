// uses-cert: stamp-file GOLD 2F46-FBC1-4645-1001
/// @file
/// Words of the self boot EEPROM U14: its addresses, its registers, what a
/// comparison found and why something could not be done.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>

#include "core/quantity.hpp"
#include "dsp/u14_constants.hpp"

namespace dsp {

/// What went wrong while reaching U14.
enum class U14Error : std::uint8_t {
    Bus,
    WrongSignature,
    BadStatus,
    BadImage,
    BadAddress,
    WriterStart,
};

/// Why U14 is not looked at.
enum class U14Refusal : std::uint8_t {
    AnalogOff,
    UpdateRunning,
    BridgeActive,
    Busy,
    WrongSource,
};

/// What the last complete read proved about U14.
enum class U14State : std::uint8_t {
    NotVerified,
    Same,
    Different,
    Blank,
    Unreadable,
};

/// What the U14 operation is doing.
enum class U14Phase : std::uint8_t { Idle, Preparing, Reading };

/// Whether a job of several steps has finished.
enum class U14Progress : std::uint8_t { More, Done };

/// Whether U14 is taken by an operation.
enum class U14Activity : std::uint8_t { Idle, Busy };

/// A byte address of the EEPROM, always inside it.
// uses-cert: stamp GOLD F463-F578-7217-E1DF
class U14Address {
public:
    /// The address this far from the start; BadAddress outside the chip.
    // uses-cert: stamp GOLD AC1C-46B7-B5A3-1366
    [[nodiscard]] static std::expected<U14Address, U14Error> at(
        core::Size<core::bytes> offset) noexcept
    {
        const auto limit = static_cast<std::int64_t>(kU14CapacityBytes);
        if (offset.value() < 0 || offset.value() >= limit) {
            return std::unexpected(U14Error::BadAddress);
        }
        return U14Address{offset};
    }

    /// The first byte of the chip.
    // uses-cert: stamp GOLD 4F82-9A6A-CFEA-C5E5
    [[nodiscard]] static U14Address first() noexcept
    {
        return U14Address{core::Size<core::bytes>{0}};
    }

    /// How far from the start.
    // uses-cert: stamp GOLD 6519-B0CF-D2FC-7285
    [[nodiscard]] core::Size<core::bytes> offset() const noexcept
    {
        return offset_;
    }

    /// Same byte.
    [[nodiscard]] bool operator==(const U14Address&) const noexcept = default;

private:
    // uses-cert: stamp GOLD A972-73EE-607A-AB27
    explicit U14Address(core::Size<core::bytes> offset) noexcept
        : offset_(offset) {}

    core::Size<core::bytes> offset_;
};

/// The electronic signature read from the chip.
// uses-cert: stamp GOLD 18DF-4C4F-5142-71E0
class U14Signature {
public:
    /// Takes the byte as it was read.
    // uses-cert: stamp GOLD 1136-62D0-5985-A5AB
    explicit U14Signature(std::byte read) noexcept : read_(read) {}

    /// True only for a 25AA1024.
    // uses-cert: stamp GOLD 4AAF-D0DB-0A10-2CDC
    [[nodiscard]] bool recognised() const noexcept
    {
        return read_ == std::byte{kU14SignatureValue};
    }

    /// The byte as it was read, for reports.
    // uses-cert: stamp GOLD 3B3B-53D1-7FEB-E806
    [[nodiscard]] std::byte value() const noexcept { return read_; }

    /// Same signature.
    [[nodiscard]] bool operator==(
        const U14Signature&) const noexcept = default;

private:
    std::byte read_;
};

/// Whether a write cycle runs inside the chip.
enum class WriteState : std::uint8_t { Idle, Busy };

/// Whether the chip accepts a write.
enum class WriteLatch : std::uint8_t { Disabled, Enabled };

/// How much of the chip is write protected.
enum class Protection : std::uint8_t { None, Quarter, Half, All };

/// The status register of the chip.
// uses-cert: stamp GOLD 662E-49CE-CE1C-7129
struct U14Status {
    /// The internal write cycle.
    WriteState write;
    /// The write enable latch.
    WriteLatch latch;
    /// The protected block.
    Protection protection;

    /// Reads the register byte; the byte of a floating line is refused.
    // uses-cert: stamp GOLD 5A31-9A1E-44A9-4FC6
    [[nodiscard]] static std::expected<U14Status, U14Error> parse(
        std::byte read) noexcept
    {
        const auto bits = std::to_integer<std::uint8_t>(read);
        if (bits == kU14StatusFloating) {
            return std::unexpected(U14Error::BadStatus);
        }
        const auto protection = static_cast<std::uint8_t>(
            (bits & kU14StatusProtection) >> kU14StatusProtectionShift);
        return U14Status{
            (bits & kU14StatusBusy) != 0 ? WriteState::Busy : WriteState::Idle,
            (bits & kU14StatusLatch) != 0 ? WriteLatch::Enabled
                                          : WriteLatch::Disabled,
            static_cast<Protection>(protection)};
    }
};

}  // namespace dsp
