// uses-cert: stamp-file GOLD 0175-ABCB-2455-6857
/// @file
/// Guard that sends a boot looping on faults to the safe image.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/reset_history.hpp"

namespace boot {

/// What the boot path does after the guard has read the reset history.
enum class GuardAction { ContinueBoot, GoToSafe };

/// Counts abnormal resets in a row and decides whether this boot must go to
/// the safe image. A count stored at the limit is held: it sends every later
/// boot of the same image to the safe image again, a restart asked by
/// software included. The history counts another image (an update) from
/// zero. recordBoot() runs once per boot, before any other initialisation,
/// and stores the counter on every boot: a boot whose write succeeded is the
/// proof that the history works. The count is cleared only by onStable(), so
/// a boot that resets by software or power-on neither adds to it nor clears
/// it.
// uses-cert: stamp GOLD 0222-843C-F857-6FC0
class BootLoopGuard {
public:
    /// Binds the guard to the history and to the abnormal resets allowed in
    /// a row before the safe image is forced.
    BootLoopGuard(IResetHistory& history, std::uint8_t maxAbnormal) noexcept;

    /// Reads the reset cause and the counter, stores the counter that
    /// follows, and takes the decision. An unreadable counter is at the
    /// limit: the boot goes to the safe image.
    void recordBoot() noexcept;

    /// Clears the counter: the running boot has proven stable. The
    /// application calls it from the stable uptime on, whether or not the
    /// image is confirmed, until it succeeds. A failure is returned to be
    /// tried again: it is not a failure of this boot's history.
    [[nodiscard]] std::expected<void, HistoryError> onStable() noexcept;

    /// Stores the counter at the limit, so that later boots know that the
    /// safe image was needed and could not be had. Writes nothing when a
    /// counter access of this boot failed.
    void holdAtLimit() noexcept;

    /// Counts a boot that must be restarted because it could not start, as
    /// one more abnormal reset. action() becomes GoToSafe, and the restart
    /// must not be asked, when the count reaches the limit or cannot be
    /// kept.
    void recordFailedBoot() noexcept;

    /// True when the counter write of recordBoot() succeeded in this boot.
    [[nodiscard]] bool bootWasRecorded() const noexcept;

    /// Decision taken by recordBoot() for this boot.
    [[nodiscard]] GuardAction action() const noexcept;

    /// Outcome of the counter accesses of this boot, apart from those of
    /// onStable(): no error when none failed, otherwise the first failure,
    /// which is never hidden.
    [[nodiscard]] std::expected<void, HistoryError> historyError()
        const noexcept;

private:
    /// Decides an abnormal boot and stores the counter that follows from it.
    void decideAbnormalBoot(std::uint8_t count) noexcept;

    /// Decides a boot that finds the counter already at the limit.
    void decideHeldBoot(std::uint8_t count) noexcept;

    /// Stores the counter, and records the failure if the write fails.
    void storeCount(std::uint8_t count) noexcept;

    /// Keeps the failure as this boot's outcome.
    void recordFailure(HistoryError error) noexcept;

    IResetHistory& history_;
    std::uint8_t maxAbnormal_;
    GuardAction action_ = GuardAction::ContinueBoot;
    bool recorded_ = false;
    std::expected<void, HistoryError> historyError_{};
};

}  // namespace boot
