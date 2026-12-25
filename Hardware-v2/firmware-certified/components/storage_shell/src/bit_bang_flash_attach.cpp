// uses-cert: stamp-file GOLD AB65-4676-FBEF-0C32
/// @file
/// IFlashAttach for the block device of U3.

#include "storage_shell/bit_bang_flash_attach.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD 8B25-55E2-E771-5703
platform::PlatformResult<storage::PartitionHandle> BitBangFlashAttach::attach(
    const storage::JedecId& probed)
{
    const auto now = io_.identity();
    if (!now) {
        return std::unexpected{now.error()};
    }
    if (*now != probed) {
        return std::unexpected{platform::PlatformError::WrongDevice};
    }
    return device_;
}

}  // namespace storage_shell
