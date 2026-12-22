// uses-cert: stamp-file GOLD 3131-8443-5872-3B46
/// @file
/// PI and PTY of an FM station.
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"

namespace radio {

/// Programme identification code, never zero.
// uses-cert: stamp GOLD 388E-E315-4D83-F7A3
class RdsProgramId {
public:
    /// BadArgument for zero.
    [[nodiscard]] static RadioResult<RdsProgramId> make(
        std::uint16_t code) noexcept;

    /// The code.
    [[nodiscard]] std::uint16_t value() const noexcept;

    /// Same code.
    [[nodiscard]] bool operator==(const RdsProgramId&) const noexcept =
        default;

private:
    explicit RdsProgramId(std::uint16_t code) noexcept;

    std::uint16_t code_;
};

/// Programme type (PTY), 0 to 31.
// uses-cert: stamp GOLD 3DF7-4EE9-3456-70A5
class ProgrammeType {
public:
    /// BadArgument above 31.
    [[nodiscard]] static RadioResult<ProgrammeType> make(
        std::uint8_t code) noexcept;

    /// The code.
    [[nodiscard]] std::uint8_t value() const noexcept;

    /// Same type.
    [[nodiscard]] bool operator==(const ProgrammeType&) const noexcept =
        default;

private:
    explicit ProgrammeType(std::uint8_t code) noexcept;

    std::uint8_t code_;
};

}  // namespace radio
