// uses-cert: stamp-file GOLD DC29-FF62-6AAB-A4E7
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
// uses-cert: stamp GOLD 00B6-A8E5-90C2-7100
class PartitionLabel {
public:
    /// The label, or BadArgument. The text must outlive the label.
    // uses-cert: stamp GOLD 4468-B4DA-BD77-8592
    [[nodiscard]] static platform::PlatformResult<PartitionLabel> make(
        std::string_view text) noexcept
    {
        if (text.empty() || text.size() > kMaxPartitionLabelBytes) {
            return std::unexpected{platform::PlatformError::BadArgument};
        }
        return PartitionLabel{text};
    }

    /// The characters.
    // uses-cert: stamp GOLD 64CE-0F91-E8A9-9CC7
    [[nodiscard]] std::string_view text() const noexcept { return text_; }

private:
    // uses-cert: stamp GOLD 268E-7441-46BE-8D41
    explicit PartitionLabel(std::string_view text) noexcept : text_{text} {}

    std::string_view text_;
};

/// A registered partition: opaque and never null.
// uses-cert: stamp GOLD 40C2-7197-2255-B701
class PartitionHandle {
public:
    /// The handle, or BadArgument for null.
    // uses-cert: stamp GOLD 563D-6E0F-4B5D-1894
    [[nodiscard]] static platform::PlatformResult<PartitionHandle> make(
        const void* partition) noexcept
    {
        if (partition == nullptr) {
            return std::unexpected{platform::PlatformError::BadArgument};
        }
        return PartitionHandle{partition};
    }

    /// The partition, for the volume adapter.
    // uses-cert: stamp GOLD 59A6-54F4-19FD-9D7D
    [[nodiscard]] const void* get() const noexcept { return partition_; }

private:
    // uses-cert: stamp GOLD 68DC-DDB6-E8AC-5094
    explicit PartitionHandle(const void* partition) noexcept
        : partition_{partition}
    {
    }

    const void* partition_;
};

/// Registers kU3FsRegion of U3, and nothing else.
// uses-cert: stamp GOLD ACB8-639A-936C-7D97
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
