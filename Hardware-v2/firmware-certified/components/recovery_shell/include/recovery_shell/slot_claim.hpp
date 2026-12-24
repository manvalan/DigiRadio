// uses-cert: stamp-file GOLD B9AB-58C3-736F-5610
/// @file
/// Who is writing the other slot: an upload or the installer, never both.
#pragma once

#include <atomic>
#include <cstdint>

namespace recovery_shell {

/// The users of the other slot.
enum class FlashUser : std::uint8_t { Nobody, Upload, Installer };

/// Taken by one user at a time, from any task.
// uses-cert: stamp GOLD E9E1-33F8-C799-5654
class SlotClaim {
public:
    /// True when the slot was free and now belongs to the user.
    [[nodiscard]] bool claim(FlashUser user) noexcept;

    /// Frees the slot if it belongs to the user.
    void release(FlashUser user) noexcept;

    /// Who holds the slot.
    [[nodiscard]] FlashUser holder() const noexcept;

private:
    std::atomic<FlashUser> holder_{FlashUser::Nobody};
};

}  // namespace recovery_shell
