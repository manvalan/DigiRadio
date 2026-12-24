// uses-cert: stamp-file GOLD F09D-150A-996C-95DE
/// @file
/// Identifiers: values that name something and take no arithmetic.
#pragma once

#include <compare>
#include <concepts>

namespace core {

/// An identifier of the family named by Tag, stored as Tag::Rep.
// uses-cert: stamp GOLD 6DE8-1D41-4496-456D
template <typename Tag>
class Id {
public:
    /// Integer that holds the identifier.
    using Rep = typename Tag::Rep;

    /// Builds the identifier from its raw number.
    // uses-cert: stamp GOLD 4E52-9667-0299-98F2
    constexpr explicit Id(Rep raw) noexcept : raw_(raw) {}

    /// An identifier is never fractional, so a floating value is refused.
    template <std::floating_point F>
    explicit Id(F raw) = delete;

    /// The raw number, for codecs and drivers.
    // uses-cert: stamp GOLD 0A23-BF90-CB3D-DDCD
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
