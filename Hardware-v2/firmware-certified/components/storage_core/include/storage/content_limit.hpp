// uses-cert: stamp-file GOLD 9907-1FF4-EC4A-38BC
/// @file
/// The largest size a user of a file expects it to have. It is a limit of
/// the content, declared by its user, not of the filesystem.
#pragma once

#include <expected>

#include "core/quantity.hpp"
#include "platform/platform_error.hpp"

namespace storage {

/// Largest expected size of one content, at least a byte and at most the
/// whole region of U3.
// uses-cert: stamp GOLD 8B54-670B-63C0-AB30
class ContentLimit {
public:
    /// The limit, or BadArgument when it is not positive or larger than
    /// kU3FsRegion.
    [[nodiscard]] static platform::PlatformResult<ContentLimit> make(
        core::Size<core::bytes> largest) noexcept;

    /// The largest size.
    // uses-cert: stamp GOLD F71B-095B-932E-365A
    [[nodiscard]] core::Size<core::bytes> largest() const noexcept
    {
        return largest_;
    }

    /// Whether a content of this declared size, as its header says, fits.
    // uses-cert: stamp GOLD 9D98-FD46-53FF-ECA2
    [[nodiscard]] bool admits(core::Size<core::bytes> declared) const noexcept
    {
        return declared > core::Size<core::bytes>{0} && declared <= largest_;
    }

private:
    // uses-cert: stamp GOLD 911B-3A3F-57BD-0600
    explicit ContentLimit(core::Size<core::bytes> largest) noexcept
        : largest_{largest}
    {
    }

    core::Size<core::bytes> largest_;
};

}  // namespace storage
