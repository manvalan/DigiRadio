// uses-cert: stamp-file GOLD CC46-D130-3518-ED41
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
// uses-cert: stamp GOLD 91F6-84E4-DC0B-6585
struct VersionPartTag {
    /// Width of a number.
    using Rep = std::uint16_t;
};

/// One number of a version.
using VersionPart = Id<VersionPartTag>;

/// A version, ordered by major, then minor, then patch.
// uses-cert: stamp GOLD 89F6-B644-4B59-B57F
class FirmwareVersion {
public:
    /// Builds the version from its three numbers.
    // uses-cert: stamp GOLD 987A-186D-5F82-C484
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
    // uses-cert: stamp GOLD 5B4C-8F23-A288-9247
    [[nodiscard]] constexpr VersionPart major() const noexcept
    {
        return major_;
    }

    /// Second number: compatible additions.
    // uses-cert: stamp GOLD A5A1-487A-8C54-A562
    [[nodiscard]] constexpr VersionPart minor() const noexcept
    {
        return minor_;
    }

    /// Third number: fixes.
    // uses-cert: stamp GOLD 8B2F-27D9-44C7-6213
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
