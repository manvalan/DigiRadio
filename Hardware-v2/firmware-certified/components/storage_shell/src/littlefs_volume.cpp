// uses-cert: stamp-file GOLD 40FF-0B30-848E-4CA4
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

/// The blocks of kFormatEraseBytes that cover the region, the last one
/// perhaps short.
// uses-cert: stamp GOLD 6212-6C1A-3202-AE22
std::uint32_t blocksIn(const core::FlashRegion& region) noexcept
{
    const auto length = region.length().value();
    const auto block = kFormatEraseBytes.value();
    return static_cast<std::uint32_t>((length + block - 1) / block);
}

/// The erased blocks of a format, counted one at a time up to all of them.
// uses-cert: stamp GOLD A50E-0ECD-4336-CD29
class BlockCount {
public:
    /// Counts up to the given blocks, at least one.
    // uses-cert: stamp GOLD F190-19F0-DE7F-E6DB
    explicit BlockCount(std::uint32_t total) noexcept : total_{total} {}

    /// One more block erased.
    // uses-cert: stamp GOLD CC89-99E1-4056-DA9F
    void add() noexcept { ++erased_; }

    /// The progress so far; add never passes the total.
    // uses-cert: stamp GOLD 55BC-9345-070C-8A50
    [[nodiscard]] storage::FormatProgress progress() const noexcept
    {
        return storage::FormatProgress::make(erased_, total_).value();
    }

private:
    std::uint32_t total_;
    std::uint32_t erased_{0};
};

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

// uses-cert: stamp GOLD 3287-FA2F-A447-5434
LittleFsVolume::LittleFsVolume(const LittleFsParts& parts,
                               const storage::U3Probe& probe) noexcept
    : parts_{parts}
{
    if (probe.status() == storage::ProbeStatus::Read) {
        probed_ = probe.id();
    }
}

// uses-cert: stamp GOLD E5CD-FA6D-E32A-E739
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

// uses-cert: stamp GOLD 3AEA-D1F7-F1CD-14D3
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

// uses-cert: stamp GOLD 9F4F-DF20-6E04-10CD
platform::PlatformStatus LittleFsVolume::wipe(
    const storage::PartitionHandle& partition)
{
    const ErasingMark mark{activity_};
    if (const auto erased = eraseAll(partition); !erased) {
        return erased;
    }
    return parts_.calls.formatEmpty(partition);
}

// uses-cert: stamp GOLD AB6D-82F9-712F-E6B3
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

// uses-cert: stamp GOLD 8D7E-3C32-A2CD-FE5A
platform::PlatformResult<storage::FsUsage> LittleFsVolume::usage() const
{
    if (!mounted_) {
        return std::unexpected{platform::PlatformError::NotPowered};
    }
    return parts_.calls.usage(*mounted_);
}

platform::PlatformResult<storage::PartitionHandle>
// uses-cert: stamp GOLD C9A6-6712-0FD7-345F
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

// uses-cert: stamp GOLD 7CCB-0CE0-5D78-D678
platform::PlatformStatus LittleFsVolume::updateGuard() const
{
    if (parts_.ota.activity() == storage::OtaActivity::Running) {
        return std::unexpected{platform::PlatformError::OtaInProgress};
    }
    return {};
}

// uses-cert: stamp GOLD CBB6-C36E-49A9-EE37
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

// uses-cert: stamp GOLD 0887-9041-2919-A5FF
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

// uses-cert: stamp GOLD E33B-1FA0-4651-AB9C
platform::PlatformStatus LittleFsVolume::eraseBlocks(
    const storage::PartitionHandle& partition,
    const core::FlashRegion& region)
{
    BlockCount count{blocksIn(region)};
    for (auto at = region.start(); at < region.end();
         at = at + kFormatEraseBytes) {
        if (const auto idle = updateGuard(); !idle) {
            return idle;
        }
        const auto done = parts_.calls.erase(partition, blockAt(at, region));
        if (!done) {
            return done;
        }
        count.add();
        parts_.progress.reached(count.progress());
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
