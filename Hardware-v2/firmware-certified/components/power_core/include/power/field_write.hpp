// uses-cert: stamp-file GOLD 6A3F-A794-42E2-2C40
/// @file
/// The new content of one field of a BQ25896 register.
#pragma once

#include <cstdint>

#include "power/bq25896_registers.hpp"

namespace power {

/// One field of a register and what it is to hold. The content never has a
/// bit outside the mask of the field.
// uses-cert: stamp GOLD A33F-9804-D578-0D18
class FieldWrite {
public:
    /// The field of the register; of the content only the bits of the mask
    /// are kept.
    // uses-cert: stamp GOLD B470-7958-2D40-816E
    [[nodiscard]] static constexpr FieldWrite within(
        ChargerRegister reg, ChargerByte mask, ChargerByte content) noexcept
    {
        const auto kept =
            static_cast<std::uint8_t>(content.value() & mask.value());
        return FieldWrite{reg, mask, ChargerByte{kept}};
    }

    /// Register of the field.
    // uses-cert: stamp GOLD 10AD-EC93-36C5-6D0C
    [[nodiscard]] constexpr ChargerRegister reg() const noexcept
    {
        return reg_;
    }

    /// Bits of the field.
    // uses-cert: stamp GOLD 8D1B-5FA5-FC59-9EF2
    [[nodiscard]] constexpr ChargerByte mask() const noexcept
    {
        return mask_;
    }

    /// Field content, already at its position.
    // uses-cert: stamp GOLD 7C76-C3C0-7871-FA78
    [[nodiscard]] constexpr ChargerByte content() const noexcept
    {
        return content_;
    }

private:
    /// Keeps a content that within has already masked.
    // uses-cert: stamp GOLD E7E6-C243-03C1-17E7
    constexpr FieldWrite(
        ChargerRegister reg, ChargerByte mask, ChargerByte content) noexcept
        : reg_{reg}, mask_{mask}, content_{content}
    {
    }

    ChargerRegister reg_;
    ChargerByte mask_;
    ChargerByte content_;
};

}  // namespace power
