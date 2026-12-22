// uses-cert: stamp-file GOLD 4C7A-0723-7DC7-211F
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
enum class U14Activity : std::uint8_t { Idle, Reading };

/// A byte address of the EEPROM, always inside it.
// uses-cert: stamp GOLD CD9F-AA9C-ED51-3B83
class U14Address {
public:
    /// The address this far from the start; BadAddress outside the chip.
    // uses-cert: stamp GOLD EA83-837F-83ED-F450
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
    // uses-cert: stamp GOLD 5BD8-2860-FE8D-4ED4
    [[nodiscard]] static U14Address first() noexcept
    {
        return U14Address{core::Size<core::bytes>{0}};
    }

    /// How far from the start.
    // uses-cert: stamp GOLD 253B-C018-9B6F-0E7A
    [[nodiscard]] core::Size<core::bytes> offset() const noexcept
    {
        return offset_;
    }

    /// Same byte.
    [[nodiscard]] bool operator==(const U14Address&) const noexcept = default;

private:
    // uses-cert: stamp GOLD 61BC-B967-EA35-E5C9
    explicit U14Address(core::Size<core::bytes> offset) noexcept
        : offset_(offset) {}

    core::Size<core::bytes> offset_;
};

/// The electronic signature read from the chip.
// uses-cert: stamp GOLD CFB0-1CB8-6F47-DBE1
class U14Signature {
public:
    /// Takes the byte as it was read.
    // uses-cert: stamp GOLD 90F2-2A27-BF21-F4E5
    explicit U14Signature(std::byte read) noexcept : read_(read) {}

    /// True only for a 25AA1024.
    // uses-cert: stamp GOLD 36F6-DCC2-A0F8-7834
    [[nodiscard]] bool recognised() const noexcept
    {
        return read_ == std::byte{kU14SignatureValue};
    }

    /// The byte as it was read, for reports.
    // uses-cert: stamp GOLD 5106-4275-6D83-15C0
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
// uses-cert: stamp GOLD A08C-0A01-2D54-2B4D
struct U14Status {
    /// The internal write cycle.
    WriteState write;
    /// The write enable latch.
    WriteLatch latch;
    /// The protected block.
    Protection protection;

    /// Reads the register byte; the byte of a floating line is refused.
    // uses-cert: stamp GOLD CBE9-3F1C-529D-4597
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
