// uses-cert: stamp-file GOLD 8BB2-781C-0F31-4477
/// @file
/// Keeps the verdict of U3 true after the boot, by reading its ID again.
/// It is in diag_board because it feeds a check: storage must not depend on
/// the diagnostic.
#pragma once

#include <atomic>

#include <optional>

#include "core/monotonic_clock.hpp"
#include "diag_board/diag_board_constants.hpp"
#include "diag_board/flash_u3_check.hpp"
#include "storage/external_flash_identity.hpp"
#include "storage/fs_service.hpp"
#include "storage/u3_boot_look.hpp"

namespace diag {

/// While the filesystem on U3 is healthy, the ID of U3 is read again
/// through its owner and compared with the one of the boot: only a real
/// reading renews the pass. A failure of the filesystem is published
/// instead when it is not healthy, and NotRun "formatting" while the volume
/// is being formatted. A boot that did not pass is never replaced. Another
/// ID than the one of the boot, seen once, stays Failed until the reboot,
/// so the image cannot confirm in that boot; a read that failed may pass
/// again, and is counted.
///
/// An image that composes no filesystem has no health to ask: there is no
/// format and no volume failure, and the ID alone is read again. A
/// filesystem composed later is given with watchVolume().
///
/// Call booted() once, before the task that ticks starts; tick() only from
/// the services loop. The read of the ID may wait up to
/// storage_shell::kSectorEraseWorstMs (600 ms) behind a sector erase, so it
/// must never run on the DSP, radio, BT or HTTP tasks. With the period of
/// the loop (svc_shell::kServicesPeriod, 100 ms) a beat of the Services
/// task is at most 700 ms after the one before, under half of the
/// boot::kHeartbeatTimeout of 10000 ms. A static_assert of the host tests
/// holds it.
// uses-cert: stamp GOLD 50EC-F98E-AF2F-4722
class U3Watch {
public:
    /// The check it feeds, the service it asks and the chip it reads; all
    /// must outlive it.
    // uses-cert: stamp GOLD 88BA-547D-A335-A1A6
    U3Watch(FlashU3Check& flash, const storage::FsService& files,
            storage::IExternalFlashIdentity& identity) noexcept
        : flash_{flash}, identity_{identity}, files_{&files}
    {
    }

    /// The same without a filesystem; both must outlive it.
    // uses-cert: stamp GOLD BC83-1429-CE9B-CF17
    U3Watch(FlashU3Check& flash,
            storage::IExternalFlashIdentity& identity) noexcept
        : flash_{flash}, identity_{identity}
    {
    }

    /// Follows the health of this filesystem too, which must outlive the
    /// watch. Call it before the task that ticks starts.
    // uses-cert: stamp GOLD 4416-1D49-1270-FA28
    void watchVolume(const storage::FsService& files) noexcept
    {
        files_ = &files;
    }

    /// Gives the check the verdict of the boot look.
    void booted(const storage::U3Look& look, core::Instant<core::ms> at);

    /// Publishes the verdict when a period has passed, or at once when the
    /// health of the volume changed. It does nothing while the volume is
    /// not yet mounted. While it is being formatted the ID is not read and
    /// the verdict says why. While U3 is busy it publishes nothing, so the
    /// last pass ages, and it asks again at the next tick.
    void tick(core::Instant<core::ms> now);

    /// When U3 last answered the ID of the boot; nothing before the first
    /// time. Any task may ask.
    [[nodiscard]] std::optional<core::Instant<core::ms>> lastIdAt()
        const noexcept;

private:
    /// What the filesystem says of U3.
    enum class Health : std::uint8_t {
        Unknown,
        Sound,
        Formatting,
        Unavailable,
        Io
    };

    /// The health of the volume; Sound when there is none to ask.
    [[nodiscard]] Health volumeHealth() const noexcept;

    /// What was published last and when.
    // uses-cert: stamp GOLD E86D-0597-1675-8C3F
    struct Published {
        Health health;
        core::Instant<core::ms> at;
    };

    /// The health the snapshot shows.
    [[nodiscard]] static Health healthOf(
        const storage::FsSnapshot& snapshot) noexcept;

    /// The health of a volume that is not there.
    [[nodiscard]] static Health unavailableHealth(
        const storage::FsDiag& diag) noexcept;

    /// Gives the check what the health calls for.
    void publish(const Published& next);

    /// Reads the ID again and gives the check what it says.
    void reread(core::Instant<core::ms> at);

    /// Notes when U3 answered the ID of the boot.
    void noteIdRead(core::Instant<core::ms> at) noexcept;

    FlashU3Check& flash_;
    storage::IExternalFlashIdentity& identity_;
    const storage::FsService* files_{nullptr};
    std::optional<storage::U3Look> passed_;
    std::optional<Published> last_;
    std::atomic<std::int64_t> idReadMs_{kNoIdRead};
};

}  // namespace diag
