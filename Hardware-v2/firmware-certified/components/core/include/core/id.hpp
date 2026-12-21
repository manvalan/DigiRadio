// uses-cert: stamp-file GOLD 9824-6F71-007C-4D7C
/// @file
/// Identifiers: values that name something and take no arithmetic.
#pragma once

#include <compare>

namespace core {

/// An identifier of the family named by Tag, stored as Tag::Rep.
// uses-cert: stamp GOLD A98E-0CE3-F67F-1DAC
template <typename Tag>
class Id {
public:
    /// Integer that holds the identifier.
    using Rep = typename Tag::Rep;

    /// Builds the identifier from its raw number.
    // uses-cert: stamp GOLD 1E07-B998-7974-29C3
    constexpr explicit Id(Rep raw) noexcept : raw_(raw) {}

    /// The raw number, for codecs and drivers.
    // uses-cert: stamp GOLD B3C8-CC2D-2ED8-F7FE
    [[nodiscard]] constexpr Rep value() const noexcept { return raw_; }

    /// Same identifier.
    [[nodiscard]] constexpr bool operator==(
        const Id &) const noexcept = default;

    /// Order of the raw numbers, to sort and to search.
    [[nodiscard]] constexpr auto operator<=>(
        const Id &) const noexcept = default;

private:
    Rep raw_;
};

}  // namespace core
