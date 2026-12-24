// uses-cert: stamp-file GOLD 8985-96C7-AEBD-F8CB
/// @file
/// IFlashAttach for the block device of U3 on the hand-driven transport.
#pragma once

#include "storage/flash_attach.hpp"
#include "storage/flash_io.hpp"

namespace storage_shell {

/// Hands out the block device of U3 as the partition of the volume, once
/// the part answers the probed ID again.
// uses-cert: stamp GOLD 1959-4FEE-13E7-C38A
class BitBangFlashAttach final : public storage::IFlashAttach {
public:
    /// The transport and the device must outlive the attach; device is
    /// the handle of the block device, never null.
    // uses-cert: stamp GOLD 42C4-1C0B-51A1-DF1A
    BitBangFlashAttach(storage::IFlashIo& io, const void* device) noexcept
        : io_{io}, device_{device}
    {
    }

    /// The block device, or WrongDevice when another part answers.
    [[nodiscard]] platform::PlatformResult<storage::PartitionHandle> attach(
        const storage::JedecId& probed) override;

private:
    storage::IFlashIo& io_;
    const void* device_;
};

}  // namespace storage_shell
