// uses-cert: stamp-file GOLD C0D5-5649-B0FA-696A
/// @file
/// IFlashAttach for the block device of U3.

#include "storage_shell/bit_bang_flash_attach.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD BC67-A10F-74F8-0ECF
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
    return storage::PartitionHandle::make(device_);
}

}  // namespace storage_shell
