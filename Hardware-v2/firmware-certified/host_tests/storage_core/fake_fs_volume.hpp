// uses-cert: stamp-file GOLD 97CD-D6E7-7294-38FD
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
// uses-cert: stamp GOLD CC94-A993-73E6-061C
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

    /// The calls, in order.
    std::vector<FsCall> calls;
    /// What the next mounts answer.
    platform::PlatformStatus mountResult{};
    /// What the next formats answer.
    platform::PlatformStatus formatResult{};
};

}  // namespace storage_test
