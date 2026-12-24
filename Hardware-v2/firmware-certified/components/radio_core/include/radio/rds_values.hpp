// uses-cert: stamp-file GOLD B027-39AA-E777-B682
/// @file
/// PI and PTY of an FM station.
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"

namespace radio {

/// Programme identification code, never zero.
// uses-cert: stamp GOLD CA0F-892F-140E-5D39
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
// uses-cert: stamp GOLD 84C5-665D-AFAB-88A8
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
