// uses-cert: stamp-file GOLD 6F6D-19F0-0BF1-3A54
/// @file
/// Why production last switched to the safe image: the durable note of it,
/// written before the board restarts there.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string_view>

#include "boot/boot_control.hpp"
#include "boot/boot_error.hpp"
#include "boot/reset_history.hpp"
#include "boot/safe_slot_arbiter.hpp"
#include "boot/slot_info.hpp"

namespace boot {

/// What made production switch to the safe image. The numbers are what is
/// stored: they never change, and a new reason takes the next one.
enum class SafeSwitchReason : std::uint8_t {
    /// Off the network with no way in, on a trial image.
    NoAccessPath,
    /// The BOOT button held at the start.
    BootButton,
    /// Too many abnormal resets in a row.
    AbnormalResets,
    /// Asked for, over the recovery route or over the maintenance link.
    Requested,
    /// The network stack or the server did not start.
    NetworkStack,
    /// The counter of the boot guard could not be read.
    GuardUnreadable,
    /// This image was rejected on trial, noted before the rollback.
    Rejected,
    /// The other slot holds an image the bootloader rolled back from.
    Rollback,
};

/// The note of the last switch. It is never erased.
// uses-cert: stamp GOLD BEF5-6910-C1EC-1F8D
class ISafeSwitchNote {
public:
    /// Lets the concrete note release its resources.
    virtual ~ISafeSwitchNote() = default;

    /// The reason of the last switch, nothing when none was ever noted, or
    /// the reason the note could not be read.
    [[nodiscard]] virtual std::expected<std::optional<SafeSwitchReason>,
                                        HistoryError>
    read() const noexcept = 0;

    /// Writes durably the reason of the switch that is about to happen.
    [[nodiscard]] virtual std::expected<void, HistoryError> record(
        SafeSwitchReason reason) noexcept = 0;
};

/// What every way into the safe slot shares.
// uses-cert: stamp GOLD 3296-3316-3421-7598
struct SafeSlotWay {
    /// Taken before the safe slot is chosen.
    SafeSlotArbiter& arbiter;
    /// Where the reason of the switch is noted.
    ISafeSwitchNote& note;
};

/// One switch to the safe image: where it goes and what is noted of it.
// uses-cert: stamp GOLD 7F62-8B75-786A-B203
struct SafeSwitch {
    /// Slot of the safe image.
    core::SlotIndex slot;
    /// Why the board goes there.
    SafeSwitchReason reason;
};

/// Selects the safe slot, notes why, then asks for the restart. Nothing is
/// noted when the slot cannot be selected. A note that cannot be written
/// does not stop the switch.
[[nodiscard]] std::expected<void, BootError> bootIntoSafeSlot(
    IBootControl& control, ISafeSwitchNote& note, SafeSwitch to);

/// Name of the reason in JSON.
[[nodiscard]] std::string_view safeSwitchReasonName(
    SafeSwitchReason reason) noexcept;

}  // namespace boot
