// uses-cert: stamp-file GOLD A043-82C7-9030-E595
/// @file
/// The largest size a user of a file expects it to have.

#include "storage/content_limit.hpp"

#include "storage/fs_region.hpp"

namespace storage {

// uses-cert: stamp GOLD 952B-C109-B8B5-8C71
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
