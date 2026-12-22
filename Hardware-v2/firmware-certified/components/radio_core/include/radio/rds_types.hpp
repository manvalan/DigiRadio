// uses-cert: stamp-file GOLD 03D1-E8EE-BFEB-C8AE
/// @file
/// Small types of the RDS element.
#pragma once

#include <cstdint>

namespace radio {

/// A block of a group.
enum class RdsBlockId : std::uint8_t { A, B, C, D };

/// The 16 bits of a block.
// uses-cert: stamp GOLD 7748-9398-8759-6735
struct RdsWord {
    /// Raw bits.
    std::uint16_t value = 0;

    /// Same bits.
    [[nodiscard]] bool operator==(const RdsWord&) const noexcept = default;
};

/// How much a block can be trusted: no errors, one or two corrected bits,
/// or anything worse.
enum class BlockQuality : std::uint8_t { Clean, Corrected, Rejected };

/// Group type and version of block B, 0 to 31: type * 2 + version.
// uses-cert: stamp GOLD 98BE-98DC-CC86-3047
struct RdsGroupCode {
    /// The five bits.
    std::uint8_t value = 0;

    /// Group type, 0 to 15.
    // uses-cert: stamp GOLD 0D45-54EB-F6E2-75B9
    [[nodiscard]] std::uint8_t type() const noexcept
    {
        return static_cast<std::uint8_t>(value / 2);
    }

    /// Whether it is a B version, with the PI again in block C.
    // uses-cert: stamp GOLD 9B3C-6F16-B847-68C2
    [[nodiscard]] bool isVersionB() const noexcept
    {
        return value % 2 != 0;
    }

    /// Same type and version.
    [[nodiscard]] bool operator==(const RdsGroupCode&) const noexcept =
        default;
};

/// Whether a status read clears the RDS interrupt.
enum class RdsIrq : std::uint8_t { Keep, Acknowledge };

/// Whether the chip is synchronized to the RDS carrier.
enum class RdsSync : std::uint8_t { Lost, Locked };

/// Whether the chip dropped groups because its FIFO was full.
enum class RdsLoss : std::uint8_t { None, Lost };

}  // namespace radio
