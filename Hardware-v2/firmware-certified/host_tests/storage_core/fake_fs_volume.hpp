// uses-cert: stamp-file GOLD C7C4-E18B-B32E-FFB8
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
// uses-cert: stamp GOLD 6C72-B1A9-DD78-4D13
struct FsCall {
    /// What was asked.
    FsOp op;
    /// Where.
    storage::FsTarget target;

    /// Equal when both members are.
    bool operator==(const FsCall&) const = default;
};

/// What the looks at the content saw and answer.
// uses-cert: stamp GOLD A2FE-606D-06AB-9C03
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
// uses-cert: stamp GOLD 9BA3-0E78-9E56-DFDE
class FakeFsVolume final : public storage::IFsVolume {
public:
    /// Records the mount and answers mountResult.
    // uses-cert: stamp GOLD BFD3-76CF-3F0D-25F3
    [[nodiscard]] platform::PlatformStatus mount(
        storage::FsTarget target) override
    {
        calls.push_back({FsOp::Mount, target});
        return mountResult;
    }

    /// Records the format and answers formatResult.
    // uses-cert: stamp GOLD 5119-1C20-295D-C286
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
    // uses-cert: stamp GOLD 6D93-A900-F8B5-D983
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
    // uses-cert: stamp GOLD F050-8F79-DC45-054A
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
