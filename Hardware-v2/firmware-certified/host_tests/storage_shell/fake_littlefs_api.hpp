// uses-cert: stamp-file GOLD 94D9-10BC-6905-6233
/// @file
/// Stand-ins for the attach, the library and the scheduler, sharing one
/// log so that the order of erases and yields can be checked.
#pragma once

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include "storage/format_progress.hpp"

#include "littlefs_test_constants.hpp"
#include "storage/heartbeat.hpp"
#include "storage/write_plan_constants.hpp"
#include "storage/yield.hpp"
#include "storage_shell/littlefs_api.hpp"

namespace storage_test {

/// Attach that answers one handle, or a failure.
// uses-cert: stamp GOLD DDCC-F0A2-57D3-FF65
class FakeAttach final : public storage::IFlashAttach {
public:
    // uses-cert: stamp GOLD F0A0-1B6D-D8E0-BA4D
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
// uses-cert: stamp GOLD 7E70-593C-5906-BF54
struct Reading {
    /// Addresses read, in order.
    std::vector<core::FlashOffset> offsets;
    /// Value of every byte read.
    std::uint8_t fill{storage::kErasedByte};
    /// What the reads answer.
    platform::PlatformStatus result{};
};

/// What the erases saw and answer.
// uses-cert: stamp GOLD 828C-602D-923B-7842
struct Erases {
    /// Blocks erased, in order.
    std::vector<core::FlashRegion> blocks;
    /// Runs inside erase, when set.
    std::function<void()> after;
    /// What the erases answer.
    platform::PlatformStatus result{};
};

/// The progress a format tells, in order.
// uses-cert: stamp GOLD DE02-1199-B4F7-01AA
class RecordingProgress final : public storage::IFormatProgressSink {
public:
    // uses-cert: stamp GOLD BAF4-C461-60FC-82A5
    void reached(const storage::FormatProgress& progress) override
    {
        seen.push_back(progress);
    }

    /// Every progress told.
    std::vector<storage::FormatProgress> seen;
};

/// Library that logs each call and fails the ones it is told to.
// uses-cert: stamp GOLD C616-779B-5D7E-7B9A
class FakeLittleFs final : public storage_shell::ILittleFsApi {
public:
    // uses-cert: stamp GOLD 84F2-F9C4-632E-18AC
    [[nodiscard]] platform::PlatformResult<core::FlashRegion> extent(
        const storage::PartitionHandle&) const override
    {
        return region;
    }

    // uses-cert: stamp GOLD E3D1-FB56-221A-FDFB
    [[nodiscard]] platform::PlatformStatus read(
        const storage::PartitionHandle&, core::FlashOffset at,
        std::span<std::uint8_t> out) const override
    {
        reading.offsets.push_back(at);
        std::ranges::fill(out, reading.fill);
        return reading.result;
    }

    // uses-cert: stamp GOLD 5E7A-9688-2DCC-3B7F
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

    // uses-cert: stamp GOLD 8BF1-D6A5-7838-E655
    [[nodiscard]] platform::PlatformStatus formatEmpty(
        const storage::PartitionHandle&) override
    {
        log.push_back("format");
        return formatResult;
    }

    // uses-cert: stamp GOLD C9AE-AB1B-B6B4-6D72
    [[nodiscard]] platform::PlatformStatus mount(
        const storage::PartitionHandle&) override
    {
        log.push_back("mount");
        return mountResult;
    }

    // uses-cert: stamp GOLD 0749-B084-FD1C-EAA1
    [[nodiscard]] platform::PlatformStatus unmount(
        const storage::PartitionHandle&) override
    {
        log.push_back("unmount");
        return {};
    }

    // uses-cert: stamp GOLD 1410-08D2-4B06-BA28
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
// uses-cert: stamp GOLD 9CB6-65F9-5E62-DF0C
class LoggingYield final : public storage::IYield {
public:
    // uses-cert: stamp GOLD BA10-C34C-1449-EA94
    explicit LoggingYield(std::vector<std::string>& log) : log_{log} {}

    // uses-cert: stamp GOLD BD30-A2F7-84CE-C6EC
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
// uses-cert: stamp GOLD B7B5-9277-170C-B685
class LoggingHeartbeat final : public storage::IHeartbeat {
public:
    // uses-cert: stamp GOLD 25B0-FB42-0D07-6244
    explicit LoggingHeartbeat(std::vector<std::string>& log) : log_{log} {}

    // uses-cert: stamp GOLD B90B-527B-B599-A5C9
    void beat() override { log_.push_back("beat"); }

private:
    std::vector<std::string>& log_;
};

}  // namespace storage_test
