// uses-cert: stamp-file GOLD 2D15-DB6B-EDDA-DAA5
/// @file
/// Stand-ins for the attach, the library and the scheduler, sharing one
/// log so that the order of erases and yields can be checked.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "littlefs_test_constants.hpp"
#include "storage/yield.hpp"
#include "storage_shell/littlefs_api.hpp"

namespace storage_test {

/// Attach that answers one handle, or a failure.
// uses-cert: stamp GOLD 95D4-FEDB-C949-0D01
class FakeAttach final : public storage::IFlashAttach {
public:
    // uses-cert: stamp GOLD DFC7-B824-2069-BD5E
    [[nodiscard]] platform::PlatformResult<storage::PartitionHandle> attach(
        const storage::JedecId& probed) override
    {
        ids.push_back(probed);
        return handle;
    }

    std::vector<storage::JedecId> ids;
    platform::PlatformResult<storage::PartitionHandle> handle =
        storage::PartitionHandle::make(&kBlocksOfU3).value();
};

/// Library that logs each call and fails the ones it is told to.
// uses-cert: stamp GOLD 5476-CD1E-F45C-BA4A
class FakeLittleFs final : public storage_shell::ILittleFsApi {
public:
    // uses-cert: stamp GOLD ACCD-B0BD-ACB5-9416
    [[nodiscard]] platform::PlatformResult<core::FlashRegion> extent(
        const storage::PartitionHandle&) const override
    {
        return region;
    }

    // uses-cert: stamp GOLD E1B4-CCB5-C180-D60D
    [[nodiscard]] platform::PlatformStatus erase(
        const storage::PartitionHandle&,
        const core::FlashRegion& block) override
    {
        log.push_back("erase");
        erased.push_back(block);
        if (afterErase) {
            afterErase();
        }
        return eraseResult;
    }

    // uses-cert: stamp GOLD 2C25-EEE2-B717-B6F4
    [[nodiscard]] platform::PlatformStatus formatEmpty(
        const storage::PartitionHandle&) override
    {
        log.push_back("format");
        return formatResult;
    }

    // uses-cert: stamp GOLD 0527-CDCA-0B23-5025
    [[nodiscard]] platform::PlatformStatus mount(
        const storage::PartitionHandle&) override
    {
        log.push_back("mount");
        return mountResult;
    }

    // uses-cert: stamp GOLD 49D7-B3E8-BFE5-06B8
    [[nodiscard]] platform::PlatformStatus unmount(
        const storage::PartitionHandle&) override
    {
        log.push_back("unmount");
        return {};
    }

    // uses-cert: stamp GOLD 5788-6E56-238A-DEBC
    [[nodiscard]] platform::PlatformResult<storage::FsUsage> usage(
        const storage::PartitionHandle&) const override
    {
        return storage::FsUsage::make(kTotalBytes, kUsedBytes).value();
    }

    std::vector<std::string> log;
    std::vector<core::FlashRegion> erased;
    std::function<void()> afterErase;
    platform::PlatformResult<core::FlashRegion> region{storage::kU3FsRegion};
    platform::PlatformStatus eraseResult{};
    platform::PlatformStatus formatResult{};
    platform::PlatformStatus mountResult{};
};

/// Scheduler that writes each yield in the log of the library.
// uses-cert: stamp GOLD 905C-AB4C-B3EA-8312
class LoggingYield final : public storage::IYield {
public:
    // uses-cert: stamp GOLD 0FF2-CA8F-262A-8DDE
    explicit LoggingYield(std::vector<std::string>& log) : log_{log} {}

    // uses-cert: stamp GOLD 2C4C-6A0F-A9E3-A42E
    void yieldFor(std::uint32_t ms) override
    {
        shortest = ms < shortest ? ms : shortest;
        log_.push_back("yield");
    }

    std::uint32_t shortest{UINT32_MAX};

private:
    std::vector<std::string>& log_;
};

}  // namespace storage_test
