// uses-cert: stamp-file GOLD 6FFF-766B-AF0D-F0C2
/// @file
/// Stand-ins for the attach, the library and the scheduler, sharing one
/// log so that the order of erases and yields can be checked.
#pragma once

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include "littlefs_test_constants.hpp"
#include "storage/heartbeat.hpp"
#include "storage/write_plan_constants.hpp"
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

/// What the reads saw and answer.
// uses-cert: stamp GOLD 1F63-7981-1992-0E7C
struct Reading {
    /// Addresses read, in order.
    std::vector<core::FlashOffset> offsets;
    /// Value of every byte read.
    std::uint8_t fill{storage::kErasedByte};
    /// What the reads answer.
    platform::PlatformStatus result{};
};

/// What the erases saw and answer.
// uses-cert: stamp GOLD 6ED7-A2D4-58BF-5854
struct Erases {
    /// Blocks erased, in order.
    std::vector<core::FlashRegion> blocks;
    /// Runs inside erase, when set.
    std::function<void()> after;
    /// What the erases answer.
    platform::PlatformStatus result{};
};

/// Library that logs each call and fails the ones it is told to.
// uses-cert: stamp GOLD 4C41-2CB6-ED0A-37E7
class FakeLittleFs final : public storage_shell::ILittleFsApi {
public:
    // uses-cert: stamp GOLD ACCD-B0BD-ACB5-9416
    [[nodiscard]] platform::PlatformResult<core::FlashRegion> extent(
        const storage::PartitionHandle&) const override
    {
        return region;
    }

    // uses-cert: stamp GOLD A3A6-91A3-BF67-5150
    [[nodiscard]] platform::PlatformStatus read(
        const storage::PartitionHandle&, core::FlashOffset at,
        std::span<std::uint8_t> out) const override
    {
        reading.offsets.push_back(at);
        std::ranges::fill(out, reading.fill);
        return reading.result;
    }

    // uses-cert: stamp GOLD 302E-BA6C-A9B8-F7FD
    [[nodiscard]] platform::PlatformStatus erase(
        const storage::PartitionHandle&,
        const core::FlashRegion& block) override
    {
        log.push_back("erase");
        erases.blocks.push_back(block);
        if (erases.after) {
            erases.after();
        }
        return erases.result;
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
    mutable Reading reading;
    Erases erases;
    platform::PlatformResult<core::FlashRegion> region{storage::kU3FsRegion};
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

/// Heartbeat that writes each beat in the log of the library.
// uses-cert: stamp GOLD 7331-C005-2143-E082
class LoggingHeartbeat final : public storage::IHeartbeat {
public:
    // uses-cert: stamp GOLD 6E3F-2378-2FBF-F45C
    explicit LoggingHeartbeat(std::vector<std::string>& log) : log_{log} {}

    // uses-cert: stamp GOLD 22E5-7BEE-63D7-A24D
    void beat() override { log_.push_back("beat"); }

private:
    std::vector<std::string>& log_;
};

}  // namespace storage_test
