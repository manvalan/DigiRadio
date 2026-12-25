// uses-cert: stamp-file GOLD 7BE4-9C3F-7528-E8B3
/// @file
/// IFlashAttach for the block device of U3 on the hand-driven transport.
#pragma once

#include "storage/flash_attach.hpp"
#include "storage/flash_io.hpp"

namespace storage_shell {

/// Hands out the block device of U3 as the partition of the volume, once
/// the part answers the probed ID again.
// uses-cert: stamp GOLD 0DAF-4BDD-3609-2294
class BitBangFlashAttach final : public storage::IFlashAttach {
public:
    /// The transport and the block device behind device must outlive the
    /// attach.
    // uses-cert: stamp GOLD 5717-42AF-6C67-D1C4
    BitBangFlashAttach(storage::IFlashIo& io,
                       storage::PartitionHandle device) noexcept
        : io_{io}, device_{device}
    {
    }

    /// The block device, or WrongDevice when another part answers.
    [[nodiscard]] platform::PlatformResult<storage::PartitionHandle> attach(
        const storage::JedecId& probed) override;

private:
    storage::IFlashIo& io_;
    storage::PartitionHandle device_;
};

}  // namespace storage_shell
