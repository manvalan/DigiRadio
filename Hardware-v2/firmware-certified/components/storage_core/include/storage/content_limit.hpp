// uses-cert: stamp-file GOLD FEEB-06F1-AD91-3F54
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
// uses-cert: stamp GOLD 26C7-28D6-2DFD-4B1C
class ContentLimit {
public:
    /// The limit, or BadArgument when it is not positive or larger than
    /// kU3FsRegion.
    [[nodiscard]] static platform::PlatformResult<ContentLimit> make(
        core::Size<core::bytes> largest) noexcept;

    /// The largest size.
    // uses-cert: stamp GOLD BF69-ADF2-4E66-03CF
    [[nodiscard]] core::Size<core::bytes> largest() const noexcept
    {
        return largest_;
    }

    /// Whether a content of this declared size, as its header says, fits.
    // uses-cert: stamp GOLD 545D-216F-6A74-3E78
    [[nodiscard]] bool admits(core::Size<core::bytes> declared) const noexcept
    {
        return declared > core::Size<core::bytes>{0} && declared <= largest_;
    }

private:
    // uses-cert: stamp GOLD 4252-2182-6E29-7B37
    explicit ContentLimit(core::Size<core::bytes> largest) noexcept
        : largest_{largest}
    {
    }

    core::Size<core::bytes> largest_;
};

}  // namespace storage
