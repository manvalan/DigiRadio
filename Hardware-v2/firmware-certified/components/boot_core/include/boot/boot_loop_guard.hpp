// uses-cert: stamp-file GOLD 787C-4B47-F256-081E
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
/// initialisation. The count is cleared only by onStable(), so a boot that
/// resets by software or power-on neither adds to it nor clears it.
// uses-cert: stamp GOLD 88C6-F640-3B0D-B0B9
class BootLoopGuard {
public:
    /// Binds the guard to the history and to the abnormal resets allowed in
    /// a row before the safe image is forced.
    BootLoopGuard(IResetHistory& history, std::uint8_t maxAbnormal) noexcept;

    /// Reads the reset cause, updates the counter and takes the decision.
    void recordBoot() noexcept;

    /// Clears the counter: the running boot has proven stable. The confirm
    /// cycle calls it only after the running image was confirmed.
    void onStable() noexcept;

    /// True once onStable() has run for this boot: the image was confirmed.
    [[nodiscard]] bool hasBeenStable() const noexcept;

    /// Decision taken by recordBoot() for this boot.
    [[nodiscard]] GuardAction action() const noexcept;

    /// Outcome of the last write of the counter; no error when none failed.
    [[nodiscard]] std::expected<void, HistoryError> historyError()
        const noexcept;

private:
    /// Decides an abnormal boot and stores the counter that follows from it.
    void decideAbnormalBoot() noexcept;

    /// Stores the counter and remembers the outcome of the write.
    void storeCount(std::uint8_t count) noexcept;

    IResetHistory& history_;
    std::uint8_t maxAbnormal_;
    GuardAction action_ = GuardAction::ContinueBoot;
    bool stable_ = false;
    std::expected<void, HistoryError> lastWrite_{};
};

}  // namespace boot
