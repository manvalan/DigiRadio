// uses-cert: stamp-file GOLD 725B-5A0D-2D6F-5E08
/// @file
/// The kind of a version: "v" and a FirmwareVersion, or a test image.

#include "boot/release_version.hpp"

#include "core/firmware_version.hpp"

namespace boot {

namespace {

/// The mark before the numbers of a release.
constexpr char kReleaseMark = 'v';

}  // namespace

// uses-cert: stamp GOLD A072-637A-D5A1-B1F1
ReleaseVersion ReleaseVersion::of(std::string_view text) noexcept
{
    if (!text.starts_with(kReleaseMark)) {
        return ReleaseVersion{VersionKind::Test};
    }
    text.remove_prefix(1);
    const bool clean = core::FirmwareVersion::parse(text).has_value();
    return ReleaseVersion{clean ? VersionKind::Clean : VersionKind::Test};
}

// uses-cert: stamp GOLD 72EA-7AC0-CD0D-716B
ReleaseVersion::ReleaseVersion(VersionKind kind) noexcept : kind_(kind) {}

// uses-cert: stamp GOLD 4DDD-DE7E-78FF-7064
VersionKind ReleaseVersion::kind() const noexcept
{
    return kind_;
}

// uses-cert: stamp GOLD A380-DCE9-D95C-9FE9
bool ReleaseVersion::allowsRelease() const noexcept
{
    return kind_ == VersionKind::Clean;
}

}  // namespace boot
