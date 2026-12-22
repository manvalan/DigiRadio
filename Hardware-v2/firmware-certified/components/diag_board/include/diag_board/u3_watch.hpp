// uses-cert: stamp-file GOLD 86C9-9EE7-0DC9-AC45
/// @file
/// Keeps the verdict of U3 true after the boot, without talking to U3.
/// It is in diag_board because it feeds a check: storage must not depend on
/// the diagnostic.
#pragma once

#include <optional>

#include "core/monotonic_clock.hpp"
#include "diag_board/flash_u3_check.hpp"
#include "storage/fs_service.hpp"
#include "storage/u3_boot_look.hpp"

namespace diag {

/// After the hand-over to esp_flash nothing may identify U3 again, so the
/// identity of the boot is published again while the filesystem on U3 is
/// healthy, and the failure of the filesystem is published instead when it
/// is not. A boot that did not pass is never replaced.
///
/// Call booted() once, before the task that ticks starts; tick() from that
/// one task.
// uses-cert: stamp GOLD 60C3-87CE-509D-1A59
class U3Watch {
public:
    /// The check it feeds and the service it asks; both must outlive it.
    // uses-cert: stamp GOLD 298D-AEEC-A25B-BB6C
    U3Watch(FlashU3Check& flash, const storage::FsService& files) noexcept
        : flash_{flash}, files_{files}
    {
    }

    /// Gives the check the verdict of the boot look.
    void booted(const storage::U3Look& look, core::Instant<core::ms> at);

    /// Publishes the verdict when a period has passed, or at once when the
    /// health of the volume changed. It does nothing while the volume is
    /// not yet mounted or is being formatted.
    void tick(core::Instant<core::ms> now);

private:
    /// What the filesystem says of U3.
    enum class Health : std::uint8_t { Unknown, Sound, Unavailable, Io };

    /// What was published last and when.
    // uses-cert: stamp GOLD A0E8-8ACE-6FAF-44AA
    struct Published {
        Health health;
        core::Instant<core::ms> at;
    };

    /// The health the snapshot shows.
    [[nodiscard]] static Health healthOf(
        const storage::FsSnapshot& snapshot) noexcept;

    /// Gives the check what the health calls for.
    void publish(const Published& next);

    FlashU3Check& flash_;
    const storage::FsService& files_;
    std::optional<storage::U3Look> passed_;
    std::optional<Published> last_;
};

}  // namespace diag
