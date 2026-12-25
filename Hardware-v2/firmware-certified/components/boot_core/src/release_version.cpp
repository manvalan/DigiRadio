// uses-cert: stamp-file GOLD 5D82-C61B-92A7-E17E
/// @file
/// The kind of a version: "v" and a FirmwareVersion, or a test image.

#include "boot/release_version.hpp"

#include "core/firmware_version.hpp"

namespace boot {

namespace {

/// The mark before the numbers of a release.
constexpr char kReleaseMark = 'v';

}  // namespace

// uses-cert: stamp GOLD CC4C-A55E-9F34-1D4F
ReleaseVersion ReleaseVersion::of(std::string_view text) noexcept
{
    if (!text.starts_with(kReleaseMark)) {
        return ReleaseVersion{VersionKind::Test};
    }
    text.remove_prefix(1);
    const bool clean = core::FirmwareVersion::parse(text).has_value();
    return ReleaseVersion{clean ? VersionKind::Clean : VersionKind::Test};
}

// uses-cert: stamp GOLD 8CCD-BE8E-7F15-333A
ReleaseVersion::ReleaseVersion(VersionKind kind) noexcept : kind_(kind) {}

// uses-cert: stamp GOLD A82B-8400-3969-E062
VersionKind ReleaseVersion::kind() const noexcept
{
    return kind_;
}

// uses-cert: stamp GOLD EB76-A2CD-4CE6-79C6
bool ReleaseVersion::allowsRelease() const noexcept
{
    return kind_ == VersionKind::Clean;
}

}  // namespace boot
