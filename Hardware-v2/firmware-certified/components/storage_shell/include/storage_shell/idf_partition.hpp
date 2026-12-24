// uses-cert: stamp-file GOLD C730-A08B-9853-FD5B
/// @file
/// The IDF view of a registered partition. Compiled for the target only.
#pragma once

#include "esp_partition.h"

#include "storage/flash_attach.hpp"

namespace storage_shell {

/// The partition that the handle was made from.
// uses-cert: stamp GOLD FF8F-3BB7-2E96-A59D
[[nodiscard]] inline const esp_partition_t* idfPartition(
    const storage::PartitionHandle& handle) noexcept
{
    return static_cast<const esp_partition_t*>(handle.get());
}

}  // namespace storage_shell
