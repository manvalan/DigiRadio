// uses-cert: stamp-file GOLD 7DB4-091F-000C-22D7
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
/// the safe image. recordBoot() runs once per boot, before any other
/// initialisation, and stores the counter on every boot: a boot whose write
/// succeeded is the proof that the history works. The count is cleared only
/// by onStable(), so a boot that resets by software or power-on neither adds
/// to it nor clears it.
// uses-cert: stamp GOLD 50E8-DB48-8148-DC66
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
    /// application calls it once the stable uptime is reached, whether or
    /// not the image is confirmed.
    void onStable() noexcept;

    /// True when the counter write of recordBoot() succeeded in this boot.
    [[nodiscard]] bool bootWasRecorded() const noexcept;

    /// Decision taken by recordBoot() for this boot.
    [[nodiscard]] GuardAction action() const noexcept;

    /// Outcome of the counter accesses of this boot: no error when none
    /// failed, otherwise the first failure, which is never hidden.
    [[nodiscard]] std::expected<void, HistoryError> historyError()
        const noexcept;

private:
    /// Decides an abnormal boot and stores the counter that follows from it.
    void decideAbnormalBoot(std::uint8_t count) noexcept;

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
