// uses-cert: stamp-file GOLD 4BD4-359C-0F6D-72DC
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
// uses-cert: stamp GOLD 7E68-0D33-28F1-E9D6
bool insideU3Region(const core::FlashRegion& region) noexcept
{
    return storage::kU3FsRegion.start() <= region.start() &&
           region.end() <= storage::kU3FsRegion.end();
}

/// The block that starts at the address, cut at the end of the region.
// uses-cert: stamp GOLD 9CBC-375A-D373-8A67
core::FlashRegion blockAt(core::FlashOffset start,
                          const core::FlashRegion& region) noexcept
{
    const auto length = std::min(kFormatEraseBytes, region.end() - start);
    return core::FlashRegion::make(start, length).value();
}

/// Shows U3 as erasing while it lives.
// uses-cert: stamp GOLD 12D6-651A-9A3C-D891
class ErasingMark {
public:
    /// Marks at once; the activity must outlive the mark.
    // uses-cert: stamp GOLD 40A7-E48A-CA55-D58D
    explicit ErasingMark(std::atomic<storage::U3Activity>& activity) noexcept
        : activity_{activity}
    {
        activity_.store(storage::U3Activity::Erasing);
    }

    /// Back to Idle, however the format ended.
    // uses-cert: stamp GOLD D2E2-19C4-E169-9164
    ~ErasingMark() { activity_.store(storage::U3Activity::Idle); }

    ErasingMark(const ErasingMark&) = delete;
    ErasingMark& operator=(const ErasingMark&) = delete;

private:
    std::atomic<storage::U3Activity>& activity_;
};

/// The read port of U3 over its attached partition.
// uses-cert: stamp GOLD E8C7-3397-D1E5-8303
class PartitionReader final : public storage::IBlockReader {
public:
    /// Both must outlive the reader.
    // uses-cert: stamp GOLD 7E5C-772D-6346-7BE1
    PartitionReader(const ILittleFsApi& calls,
                    const storage::PartitionHandle& partition) noexcept
        : calls_{calls}, partition_{partition}
    {
    }

    /// Fills the whole buffer from the address of U3, or fails.
    // uses-cert: stamp GOLD 5A0E-6F42-8EE4-7C87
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

}  // namespace

// uses-cert: stamp GOLD 10E9-CFDF-3D52-8AB4
LittleFsVolume::LittleFsVolume(const LittleFsParts& parts,
                               const storage::U3Probe& probe) noexcept
    : parts_{parts}
{
    if (probe.status() == storage::ProbeStatus::Read) {
        probed_ = probe.id();
    }
}

// uses-cert: stamp GOLD D955-C6F1-6C89-628D
platform::PlatformStatus LittleFsVolume::mount(storage::FsTarget target)
{
    if (mounted_) {
        return std::unexpected{platform::PlatformError::Busy};
    }
    const auto partition = partitionFor(target);
    if (!partition) {
        return std::unexpected{partition.error()};
    }
    const auto done = parts_.calls.mount(*partition);
    if (done) {
        mounted_ = *partition;
    }
    return done;
}

// uses-cert: stamp GOLD 65C6-45EB-2D3E-DE84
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

// uses-cert: stamp GOLD 97BE-DF59-F8DA-0811
platform::PlatformStatus LittleFsVolume::wipe(
    const storage::PartitionHandle& partition)
{
    const ErasingMark mark{activity_};
    if (const auto erased = eraseAll(partition); !erased) {
        return erased;
    }
    return parts_.calls.formatEmpty(partition);
}

// uses-cert: stamp GOLD EE3E-A795-DF83-E337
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

// uses-cert: stamp GOLD 9674-1269-1774-D015
platform::PlatformResult<storage::FsUsage> LittleFsVolume::usage() const
{
    if (!mounted_) {
        return std::unexpected{platform::PlatformError::NotPowered};
    }
    return parts_.calls.usage(*mounted_);
}

platform::PlatformResult<storage::PartitionHandle>
// uses-cert: stamp GOLD 42F4-0DC5-7D49-DD94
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

// uses-cert: stamp GOLD F5C7-A27E-7E64-7D61
platform::PlatformStatus LittleFsVolume::updateGuard() const
{
    if (parts_.ota.activity() == storage::OtaActivity::Running) {
        return std::unexpected{platform::PlatformError::OtaInProgress};
    }
    return {};
}

// uses-cert: stamp GOLD 96DE-89F8-DB8A-AD54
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

// uses-cert: stamp GOLD 926B-692E-A831-A9EB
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

// uses-cert: stamp GOLD 1CBD-6841-F314-A6F4
platform::PlatformStatus LittleFsVolume::eraseBlocks(
    const storage::PartitionHandle& partition,
    const core::FlashRegion& region)
{
    for (auto at = region.start(); at < region.end();
         at = at + kFormatEraseBytes) {
        if (const auto idle = updateGuard(); !idle) {
            return idle;
        }
        const auto done = parts_.calls.erase(partition, blockAt(at, region));
        if (!done) {
            return done;
        }
        parts_.heart.beat();
        parts_.yield.yieldFor(kFormatYieldMs);
    }
    return {};
}

#ifdef ESP_PLATFORM
// uses-cert: stamp GOLD DD14-A985-BF2D-93D8
platform::PlatformStatus IdfLittleFsApi::formatEmpty(
    const storage::PartitionHandle& partition)
{
    return idfStatus(
        esp_littlefs_format_partition(idfPartition(partition)));
}
#endif

}  // namespace storage_shell
