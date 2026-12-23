// uses-cert: stamp-file GOLD 776A-EB1B-FA16-94B6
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

/// What the looks at the content saw and answer.
// uses-cert: stamp GOLD A5BE-6253-BB53-1376
struct FsLook {
    /// Targets looked at, in order.
    std::vector<storage::FsTarget> seen;
    /// Runs inside content, when set.
    std::function<void()> during;
    /// What content answers: written, unless a test says blank.
    platform::PlatformResult<storage::FsContent> result{
        storage::FsContent::Written};
};

/// Volume that records each call and fails the ones it is told to.
// uses-cert: stamp GOLD BECE-AA8E-7A8F-3C3D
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

    /// Records the look and answers look.result.
    // uses-cert: stamp GOLD 82F0-0D8B-8E3A-CFD6
    [[nodiscard]] platform::PlatformResult<storage::FsContent> content(
        storage::FsTarget target) override
    {
        look.seen.push_back(target);
        if (look.during) {
            look.during();
        }
        return look.result;
    }

    /// Answers usageResult.
    // uses-cert: stamp GOLD 779C-97BE-16C0-3EE2
    [[nodiscard]] platform::PlatformResult<storage::FsUsage> usage()
        const override
    {
        return usageResult;
    }

    /// The looks at the content.
    FsLook look;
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
