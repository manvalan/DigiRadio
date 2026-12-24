// uses-cert: stamp-file GOLD A5CB-0A41-B5DD-827E
/// @file
/// The largest size a user of a file expects it to have.

#include "storage/content_limit.hpp"

#include "storage/fs_region.hpp"

namespace storage {

// uses-cert: stamp GOLD AA2F-C022-5ED4-B372
platform::PlatformResult<ContentLimit> ContentLimit::make(
    core::Size<core::bytes> largest) noexcept
{
    if (largest <= core::Size<core::bytes>{0} ||
        largest > kU3FsRegion.length()) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    return ContentLimit{largest};
}

}  // namespace storage
