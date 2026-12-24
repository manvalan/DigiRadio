// uses-cert: stamp-file GOLD 96A4-CB48-DA3B-FC61
/// @file
/// The version of the running image, as far as a release is concerned.
#pragma once

#include <cstdint>
#include <string_view>

namespace boot {

/// What kind of version an image carries. Clean: "v" and three numbers,
/// what a release is. Test: anything else, a suffix such as "-sim",
/// "-dirty" or "-1935-g28731ae2" included.
enum class VersionKind : std::uint8_t { Clean, Test };

/// The version of the running image, read once: only a Clean one may be
/// confirmed as released. A test image always waits the hour.
// uses-cert: stamp GOLD CFC0-1E5B-BD3E-EC45
class ReleaseVersion {
public:
    /// The kind of the text of the app descriptor.
    [[nodiscard]] static ReleaseVersion of(std::string_view text) noexcept;

    /// Its kind.
    [[nodiscard]] VersionKind kind() const noexcept;

    /// Whether a release consent may shorten the window.
    [[nodiscard]] bool allowsRelease() const noexcept;

private:
    explicit ReleaseVersion(VersionKind kind) noexcept;

    VersionKind kind_;
};

}  // namespace boot
