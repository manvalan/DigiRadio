// uses-cert: stamp-file GOLD 196C-978A-B3E2-4FC8
/// @file
/// The one ordered restart of a trial image whose rejection failed: with no
/// image the rollback can name, the bootloader still discards a trial image
/// at the next boot.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/boot_control.hpp"
#include "boot/boot_state_query.hpp"
#include "boot/reset_history.hpp"

namespace boot {

/// Puts the board quiet before a restart.
// uses-cert: stamp GOLD 6BCD-B99E-E6FA-E946
class IRestartQuiet {
public:
    /// Lets the concrete adapter release its resources.
    virtual ~IRestartQuiet() = default;

    /// Mutes the output. A failure does not stop the restart.
    virtual void mute() = 0;

    /// Powers the analog domain off. A failure does not stop the restart.
    virtual void analogOff() = 0;
};

/// Whether the restart for a failed rejection was made for the running image.
enum class RejectRestartMade : std::uint8_t { No, Yes };

/// Persistent note of the restart made for a failed rejection. It belongs to
/// the running image: the note of another image reads as No.
// uses-cert: stamp GOLD 475F-E45B-9C93-BA7A
class IRejectRestartNote {
public:
    /// Lets the concrete note release its resources.
    virtual ~IRejectRestartNote() = default;

    /// The note of the running image, or why it could not be read.
    [[nodiscard]] virtual std::expected<RejectRestartMade, HistoryError> read()
        const noexcept = 0;

    /// Writes durably that the restart is made for the running image.
    [[nodiscard]] virtual std::expected<void, HistoryError>
    record() noexcept = 0;
};

/// What the restart is decided and made ready with.
// uses-cert: stamp GOLD F833-EE8F-BFB4-EC7F
struct RejectRestartParts {
    /// State of the running image.
    const IBootStateQuery& image;
    /// Mute and analog supply.
    IRestartQuiet& quiet;
    /// Note that keeps the restart to one for each image.
    IRejectRestartNote& note;
};

/// Restarts a trial image once after its rejection failed. An image that is
/// not on trial, a Valid one above all, is never restarted; nor is one whose
/// note cannot be read or written, since its restarts could not be counted.
// uses-cert: stamp GOLD 50FA-6C3A-FA9B-5E05
class RejectRestart {
public:
    /// The parts must outlive this.
    explicit RejectRestart(RejectRestartParts parts) noexcept;

    /// Mutes, powers the analog domain off, writes the note and only then
    /// asks the control to restart. Does nothing once the note is written.
    void restartOnce(IBootControl& control);

private:
    RejectRestartParts parts_;
};

}  // namespace boot
