// uses-cert: stamp-file GOLD D82A-1FEF-6216-E4E9
/// @file
/// IFlashAttach for the block device of U3.

#include "storage_shell/bit_bang_flash_attach.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD 30F3-3DF6-B705-EE13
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
