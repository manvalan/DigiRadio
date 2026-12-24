// uses-cert: stamp-file GOLD E563-BD95-59D0-44E4
/// @file
/// Who is writing the other slot: an upload or the installer, never both.
#pragma once

#include <atomic>
#include <cstdint>

namespace recovery_shell {

/// The users of the other slot.
enum class FlashUser : std::uint8_t { Nobody, Upload, Installer };

/// Taken by one user at a time, from any task.
// uses-cert: stamp GOLD ED90-CFB6-BDAD-BC87
class SlotClaim {
public:
    /// True when the slot was free and now belongs to the user.
    [[nodiscard]] bool claim(FlashUser user) noexcept;

    /// Frees the slot if it belongs to the user.
    void release(FlashUser user) noexcept;

    /// Who holds the slot.
    [[nodiscard]] FlashUser holder() const noexcept;

    /// The installer starts to work, the download included, which holds no
    /// slot.
    void announceInstaller() noexcept;

    /// The installer rests.
    void withdrawInstaller() noexcept;

    /// True while the installer holds the slot or is announced.
    [[nodiscard]] bool installing() const noexcept;

private:
    std::atomic<FlashUser> holder_{FlashUser::Nobody};
    std::atomic<bool> announced_{false};
};

}  // namespace recovery_shell
