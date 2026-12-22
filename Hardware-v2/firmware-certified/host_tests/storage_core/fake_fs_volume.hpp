// uses-cert: stamp-file GOLD BED4-5A2E-E5C4-4451
/// @file
/// Stand-in for the filesystem volume: it records the calls and can be told
/// to fail them.
#pragma once

#include <cstdint>
#include <expected>
#include <vector>

#include "storage/fs_volume.hpp"

namespace storage_test {

/// Kind of a call made on the volume.
enum class FsOp : std::uint8_t { Mount, Format };

/// One call made on the volume.
// uses-cert: stamp GOLD 04C5-AB00-4A42-0A00
struct FsCall {
    /// What was asked.
    FsOp op;
    /// Where.
    storage::FsTarget target;

    /// Equal when both members are.
    bool operator==(const FsCall&) const = default;
};

/// Volume that records each call and fails the ones it is told to.
// uses-cert: stamp GOLD E151-81D2-6668-241E
class FakeFsVolume final : public storage::IFsVolume {
public:
    /// Records the mount and answers mountResult.
    // uses-cert: stamp GOLD 10AA-67EE-EE27-B755
    [[nodiscard]] platform::PlatformStatus mount(
        storage::FsTarget target) override
    {
        calls.push_back({FsOp::Mount, target});
        return mountResult;
    }

    /// Records the format and answers formatResult.
    // uses-cert: stamp GOLD 1045-A338-F992-C63C
    [[nodiscard]] platform::PlatformStatus format(
        storage::FsTarget target) override
    {
        calls.push_back({FsOp::Format, target});
        return formatResult;
    }

    /// Answers usageResult.
    // uses-cert: stamp GOLD 779C-97BE-16C0-3EE2
    [[nodiscard]] platform::PlatformResult<storage::FsUsage> usage()
        const override
    {
        return usageResult;
    }

    /// The calls, in order.
    std::vector<FsCall> calls;
    /// What the next mounts answer.
    platform::PlatformStatus mountResult{};
    /// What the next formats answer.
    platform::PlatformStatus formatResult{};
    /// What usage answers; a failure stands for "not mounted".
    platform::PlatformResult<storage::FsUsage> usageResult =
        std::unexpected{platform::PlatformError::NotPowered};
};

}  // namespace storage_test
