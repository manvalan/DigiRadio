// uses-cert: stamp-file GOLD 1334-590E-CBE6-A696
/// @file
/// Mount, usage and format of U3. This is the only source that names the
/// format of the library.
///
/// The format of esp_littlefs erases only the superblock pair: it does not
/// wipe the partition and yields nowhere of its own. A commanded format
/// must lose every file while the watchdog and the other tasks are served,
/// so the region is erased here first, one block and one yield at a time,
/// and the library formats afterwards.
#include "storage_shell/littlefs_volume.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

#include "storage/block_reader.hpp"
#include "storage/fs_blank.hpp"
#include "storage/fs_region.hpp"
#include "storage_shell/storage_shell_constants.hpp"

#ifdef ESP_PLATFORM
#include "esp_littlefs.h"

#include "storage_shell/idf_littlefs_api.hpp"
#include "storage_shell/idf_partition.hpp"
#include "storage_shell/idf_status.hpp"
#endif

namespace storage_shell {
namespace {

/// Whether every byte of the region belongs to the region of U3.
// uses-cert: stamp GOLD 3531-A125-0253-9A95
bool insideU3Region(const core::FlashRegion& region) noexcept
{
    return storage::kU3FsRegion.start() <= region.start() &&
           region.end() <= storage::kU3FsRegion.end();
}

/// The block that starts at the address, cut at the end of the region.
// uses-cert: stamp GOLD 5E02-8041-E2EA-3E5B
core::FlashRegion blockAt(core::FlashOffset start,
                          const core::FlashRegion& region) noexcept
{
    const auto length = std::min(kFormatEraseBytes, region.end() - start);
    return core::FlashRegion::make(start, length).value();
}

/// Shows U3 as erasing while it lives.
// uses-cert: stamp GOLD 6210-9F78-6018-A3BA
class ErasingMark {
public:
    /// Marks at once; the activity must outlive the mark.
    // uses-cert: stamp GOLD 6089-12DE-8544-79F4
    explicit ErasingMark(std::atomic<storage::U3Activity>& activity) noexcept
        : activity_{activity}
    {
        activity_.store(storage::U3Activity::Erasing);
    }

    /// Back to Idle, however the format ended.
    // uses-cert: stamp GOLD BCA6-3692-7E21-4AA3
    ~ErasingMark() { activity_.store(storage::U3Activity::Idle); }

    ErasingMark(const ErasingMark&) = delete;
    ErasingMark& operator=(const ErasingMark&) = delete;

private:
    std::atomic<storage::U3Activity>& activity_;
};

/// The read port of U3 over its attached partition.
// uses-cert: stamp GOLD DDCA-E85E-3A86-B425
class PartitionReader final : public storage::IBlockReader {
public:
    /// Both must outlive the reader.
    // uses-cert: stamp GOLD EEF4-2E28-E32D-C5B6
    PartitionReader(const ILittleFsApi& calls,
                    const storage::PartitionHandle& partition) noexcept
        : calls_{calls}, partition_{partition}
    {
    }

    /// Fills the whole buffer from the address of U3, or fails.
    // uses-cert: stamp GOLD D498-3806-7BDC-CC57
    [[nodiscard]] platform::PlatformResult<std::size_t> read(
        std::uint32_t offset, std::span<std::uint8_t> buffer) override
    {
        const core::FlashOffset at{core::Size<core::bytes>{offset}};
        const auto done = calls_.read(partition_, at, buffer);
        if (!done) {
            return std::unexpected{done.error()};
        }
        return buffer.size();
    }

private:
    const ILittleFsApi& calls_;
    const storage::PartitionHandle& partition_;
};

/// Erases one block and takes how long it lasted.
// uses-cert: stamp GOLD BC86-F56D-D43C-EAFE
platform::PlatformStatus eraseTimed(
    const LittleFsParts& parts, const storage::PartitionHandle& partition,
    const core::FlashRegion& block)
{
    const storage::ClockMark began = parts.timing.mark();
    const auto done = parts.calls.erase(partition, block);
    parts.timing.blockErased(began);
    return done;
}

}  // namespace

// uses-cert: stamp GOLD F173-D4C2-5AC4-8953
LittleFsVolume::LittleFsVolume(const LittleFsParts& parts,
                               const storage::U3Probe& probe) noexcept
    : parts_{parts}
{
    if (probe.status() == storage::ProbeStatus::Read) {
        probed_ = probe.id();
    }
}

// uses-cert: stamp GOLD BDA0-95CB-E0B5-2775
platform::PlatformStatus LittleFsVolume::mount(storage::FsTarget target)
{
    if (mounted_) {
        return std::unexpected{platform::PlatformError::Busy};
    }
    const auto partition = partitionFor(target);
    if (!partition) {
        return std::unexpected{partition.error()};
    }
    const storage::ClockMark began = parts_.timing.mark();
    const auto done = parts_.calls.mount(*partition);
    parts_.timing.mounted(began);
    if (done) {
        mounted_ = *partition;
    }
    return done;
}

// uses-cert: stamp GOLD 1238-18F8-FA20-D97F
platform::PlatformStatus LittleFsVolume::format(storage::FsTarget target)
{
    if (const auto down = unmountIfMounted(); !down) {
        return down;
    }
    if (const auto idle = updateGuard(); !idle) {
        return idle;
    }
    const auto partition = partitionFor(target);
    if (!partition) {
        return std::unexpected{partition.error()};
    }
    return wipe(*partition);
}

// uses-cert: stamp GOLD 9AD5-55A6-96DD-B57B
platform::PlatformStatus LittleFsVolume::wipe(
    const storage::PartitionHandle& partition)
{
    const ErasingMark mark{activity_};
    const storage::ClockMark began = parts_.timing.mark();
    if (const auto erased = eraseAll(partition); !erased) {
        return erased;
    }
    const auto written = parts_.calls.formatEmpty(partition);
    if (written) {
        parts_.timing.formatRan(began);
    }
    return written;
}

// uses-cert: stamp GOLD 85E2-6539-05A6-C1A6
platform::PlatformResult<storage::FsContent> LittleFsVolume::content(
    storage::FsTarget target)
{
    const auto partition = partitionFor(target);
    if (!partition) {
        return std::unexpected{partition.error()};
    }
    PartitionReader reader{parts_.calls, *partition};
    return storage::sampledContent(reader);
}

// uses-cert: stamp GOLD 4821-531C-533B-332F
platform::PlatformResult<storage::FsUsage> LittleFsVolume::usage() const
{
    if (!mounted_) {
        return std::unexpected{platform::PlatformError::NotPowered};
    }
    return parts_.calls.usage(*mounted_);
}

platform::PlatformResult<storage::PartitionHandle>
// uses-cert: stamp GOLD 06DD-65BA-3A05-8531
LittleFsVolume::partitionFor(storage::FsTarget target)
{
    if (target != storage::FsTarget::ExternalFlash) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    if (!probed_) {
        return std::unexpected{platform::PlatformError::NotPowered};
    }
    return parts_.flash.attach(*probed_);
}

// uses-cert: stamp GOLD FE0D-26E4-7F47-1BC2
platform::PlatformStatus LittleFsVolume::updateGuard() const
{
    if (parts_.ota.activity() == storage::OtaActivity::Running) {
        return std::unexpected{platform::PlatformError::OtaInProgress};
    }
    return {};
}

// uses-cert: stamp GOLD 1268-98AD-0F2B-EF5C
platform::PlatformStatus LittleFsVolume::unmountIfMounted()
{
    if (!mounted_) {
        return {};
    }
    const auto done = parts_.calls.unmount(*mounted_);
    if (done) {
        mounted_.reset();
    }
    return done;
}

// uses-cert: stamp GOLD C8B2-6540-165A-7143
platform::PlatformStatus LittleFsVolume::eraseAll(
    const storage::PartitionHandle& partition)
{
    const auto region = parts_.calls.extent(partition);
    if (!region) {
        return std::unexpected{region.error()};
    }
    if (!insideU3Region(*region)) {
        return std::unexpected{platform::PlatformError::Denied};
    }
    return eraseBlocks(partition, *region);
}

// uses-cert: stamp GOLD 14E9-692E-7B23-6429
platform::PlatformStatus LittleFsVolume::eraseBlocks(
    const storage::PartitionHandle& partition,
    const core::FlashRegion& region)
{
    for (auto at = region.start(); at < region.end();
         at = at + kFormatEraseBytes) {
        if (const auto idle = updateGuard(); !idle) {
            return idle;
        }
        const auto done = eraseTimed(parts_, partition, blockAt(at, region));
        if (!done) {
            return done;
        }
        parts_.heart.beat();
        parts_.yield.yieldFor(kFormatYieldMs);
    }
    return {};
}

#ifdef ESP_PLATFORM
// uses-cert: stamp GOLD A0B4-1875-7E10-1873
platform::PlatformStatus IdfLittleFsApi::formatEmpty(
    const storage::PartitionHandle& partition)
{
    return idfStatus(
        esp_littlefs_format_partition(idfPartition(partition)));
}
#endif

}  // namespace storage_shell
