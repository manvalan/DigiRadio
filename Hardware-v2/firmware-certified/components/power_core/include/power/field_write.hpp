// uses-cert: stamp-file GOLD A05E-48D1-5B5A-AC08
/// @file
/// The new content of one field of a BQ25896 register.
#pragma once

#include <cstdint>

#include "power/bq25896_registers.hpp"

namespace power {

/// One field of a register and what it is to hold. The content never has a
/// bit outside the mask of the field.
// uses-cert: stamp GOLD 902E-CDDB-7AFA-AF6A
class FieldWrite {
public:
    /// The field of the register; of the content only the bits of the mask
    /// are kept.
    // uses-cert: stamp GOLD DD19-8F1D-E42C-D4E5
    [[nodiscard]] static constexpr FieldWrite within(
        ChargerRegister reg, ChargerByte mask, ChargerByte content) noexcept
    {
        const auto kept =
            static_cast<std::uint8_t>(content.value() & mask.value());
        return FieldWrite{reg, mask, ChargerByte{kept}};
    }

    /// Register of the field.
    // uses-cert: stamp GOLD 3D6C-22C7-2132-FD58
    [[nodiscard]] constexpr ChargerRegister reg() const noexcept
    {
        return reg_;
    }

    /// Bits of the field.
    // uses-cert: stamp GOLD DD7F-F1FA-5E47-F4B9
    [[nodiscard]] constexpr ChargerByte mask() const noexcept
    {
        return mask_;
    }

    /// Field content, already at its position.
    // uses-cert: stamp GOLD 4C78-3E30-0702-EEEC
    [[nodiscard]] constexpr ChargerByte content() const noexcept
    {
        return content_;
    }

private:
    /// Keeps a content that within has already masked.
    // uses-cert: stamp GOLD ED95-A652-1E0E-BB70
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
