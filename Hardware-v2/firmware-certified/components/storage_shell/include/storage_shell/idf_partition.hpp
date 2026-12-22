// uses-cert: stamp-file GOLD 7E1C-5CC7-F705-19C7
/// @file
/// The IDF view of a registered partition. Compiled for the target only.
#pragma once

#include "esp_partition.h"

#include "storage/flash_attach.hpp"

namespace storage_shell {

/// The partition that the handle was made from.
// uses-cert: stamp GOLD 7F9E-AFF4-D599-FB5E
[[nodiscard]] inline const esp_partition_t* idfPartition(
    const storage::PartitionHandle& handle) noexcept
{
    return static_cast<const esp_partition_t*>(handle.get());
}

}  // namespace storage_shell
