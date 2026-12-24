// uses-cert: stamp-file GOLD 953C-A765-27E5-F633
/// @file
/// Version of a firmware image, as major.minor.patch.
#pragma once

#include <compare>
#include <cstdint>
#include <expected>
#include <string_view>

#include "core/id.hpp"

namespace core {

/// Why a version text was refused.
enum class VersionError : std::uint8_t {
    /// Not three decimal numbers separated by dots.
    Malformed,
    /// A number does not fit a version part.
    PartTooLarge
};

/// Family of the numbers of a version.
// uses-cert: stamp GOLD 509D-A82A-CC98-0311
struct VersionPartTag {
    /// Width of a number.
    using Rep = std::uint16_t;
};

/// One number of a version.
using VersionPart = Id<VersionPartTag>;

/// A version, ordered by major, then minor, then patch.
// uses-cert: stamp GOLD 1544-9A93-D3CC-43F0
class FirmwareVersion {
public:
    /// Builds the version from its three numbers.
    // uses-cert: stamp GOLD 1945-BA87-43F5-DDC5
    constexpr FirmwareVersion(VersionPart major, VersionPart minor,
                              VersionPart patch) noexcept
        : major_(major), minor_(minor), patch_(patch)
    {
    }

    /// Reads "major.minor.patch": decimal digits only, nothing around them.
    /// Parts are checked left to right and the first wrong one is reported.
    [[nodiscard]] static std::expected<FirmwareVersion, VersionError> parse(
        std::string_view text) noexcept;

    /// First number: incompatible changes.
    // uses-cert: stamp GOLD 4815-3963-6192-B7EE
    [[nodiscard]] constexpr VersionPart major() const noexcept
    {
        return major_;
    }

    /// Second number: compatible additions.
    // uses-cert: stamp GOLD C008-C4DC-9853-97CB
    [[nodiscard]] constexpr VersionPart minor() const noexcept
    {
        return minor_;
    }

    /// Third number: fixes.
    // uses-cert: stamp GOLD 6133-C143-F09B-9189
    [[nodiscard]] constexpr VersionPart patch() const noexcept
    {
        return patch_;
    }

    /// Same three numbers.
    [[nodiscard]] constexpr bool operator==(
        const FirmwareVersion &) const noexcept = default;

    /// Order of the releases.
    [[nodiscard]] constexpr auto operator<=>(
        const FirmwareVersion &) const noexcept = default;

private:
    VersionPart major_;
    VersionPart minor_;
    VersionPart patch_;
};

}  // namespace core
