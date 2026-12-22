// uses-cert: stamp-file GOLD 2A19-FC9A-BF07-B850
/// @file
/// Stand-in for the filesystem volume: it records the calls and can be told
/// to fail them.
#pragma once

#include <cstdint>
#include <expected>
#include <functional>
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
// uses-cert: stamp GOLD A636-0045-C06E-83A2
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
    // uses-cert: stamp GOLD EA19-BA25-D8B2-09C2
    [[nodiscard]] platform::PlatformStatus format(
        storage::FsTarget target) override
    {
        calls.push_back({FsOp::Format, target});
        if (duringFormat) {
            duringFormat();
        }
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
    /// Runs inside format, when set.
    std::function<void()> duringFormat;
    /// What the next formats answer.
    platform::PlatformStatus formatResult{};
    /// What usage answers; a failure stands for "not mounted".
    platform::PlatformResult<storage::FsUsage> usageResult =
        std::unexpected{platform::PlatformError::NotPowered};
};

}  // namespace storage_test
