// uses-cert: stamp-file GOLD E2A9-1277-CED3-85FB
/// @file
/// Identifiers: values that name something and take no arithmetic.
#pragma once

#include <compare>
#include <concepts>

namespace core {

/// An identifier of the family named by Tag, stored as Tag::Rep.
// uses-cert: stamp GOLD 2E50-5C95-3B31-F089
template <typename Tag>
class Id {
public:
    /// Integer that holds the identifier.
    using Rep = typename Tag::Rep;

    /// Builds the identifier from its raw number.
    // uses-cert: stamp GOLD 1E07-B998-7974-29C3
    constexpr explicit Id(Rep raw) noexcept : raw_(raw) {}

    /// An identifier is never fractional, so a floating value is refused.
    template <std::floating_point F>
    explicit Id(F raw) = delete;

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
