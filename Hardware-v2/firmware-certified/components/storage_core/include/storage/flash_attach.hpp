// uses-cert: stamp-file GOLD 4AB6-66C8-B4E9-C9B3
/// @file
/// Seam that turns U3 into a partition the filesystem can mount.
#pragma once

#include <expected>
#include <string_view>

#include "platform/platform_error.hpp"
#include "storage/fs_region.hpp"
#include "storage/jedec_id.hpp"

namespace storage {

/// A label of 1 to kMaxPartitionLabelBytes characters.
// uses-cert: stamp GOLD B846-DDD1-C436-1F1F
class PartitionLabel {
public:
    /// The label, or BadArgument. The text must outlive the label.
    // uses-cert: stamp GOLD BF4C-5121-C220-525E
    [[nodiscard]] static platform::PlatformResult<PartitionLabel> make(
        std::string_view text) noexcept
    {
        if (text.empty() || text.size() > kMaxPartitionLabelBytes) {
            return std::unexpected{platform::PlatformError::BadArgument};
        }
        return PartitionLabel{text};
    }

    /// The characters.
    // uses-cert: stamp GOLD A025-7628-6B6E-2C4B
    [[nodiscard]] std::string_view text() const noexcept { return text_; }

private:
    // uses-cert: stamp GOLD 21C8-1EB2-4B93-A67B
    explicit PartitionLabel(std::string_view text) noexcept : text_{text} {}

    std::string_view text_;
};

/// A registered partition: opaque and never null.
// uses-cert: stamp GOLD 0840-87AC-2756-6C9F
class PartitionHandle {
public:
    /// The handle, or BadArgument for null.
    // uses-cert: stamp GOLD 0EAC-5F8E-4118-79B8
    [[nodiscard]] static platform::PlatformResult<PartitionHandle> make(
        const void* partition) noexcept
    {
        if (partition == nullptr) {
            return std::unexpected{platform::PlatformError::BadArgument};
        }
        return PartitionHandle{partition};
    }

    /// The partition, for the volume adapter.
    // uses-cert: stamp GOLD 6F5A-0064-2D21-3882
    [[nodiscard]] const void* get() const noexcept { return partition_; }

private:
    // uses-cert: stamp GOLD FF44-2937-0925-A951
    explicit PartitionHandle(const void* partition) noexcept
        : partition_{partition}
    {
    }

    const void* partition_;
};

/// Registers kU3FsRegion of U3, and nothing else.
// uses-cert: stamp GOLD FE0A-A6A4-1659-ACA8
class IFlashAttach {
public:
    /// Implementations are released through this interface.
    virtual ~IFlashAttach() = default;

    /// The partition over U3, once its ID read again equals probed. A later
    /// call answers the same partition.
    [[nodiscard]] virtual platform::PlatformResult<PartitionHandle> attach(
        const JedecId& probed) = 0;
};

}  // namespace storage
