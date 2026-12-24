// uses-cert: stamp-file GOLD F790-1063-E4AA-32DC
/// @file
/// Reset cause and persistent abnormal-reset counter read by the boot guard.
#pragma once

#include <cstdint>
#include <expected>

namespace boot {

/// Cause of the reset that started the current boot.
/// External is the RESET button; DeepSleep is a wake-up. Both are normal.
enum class ResetKind {
    PowerOn,
    Software,
    External,
    DeepSleep,
    Panic,
    Watchdog,
    Brownout,
    Other
};

/// Reasons why the reset history cannot read or store the counter.
enum class HistoryError { ReadFailed, WriteFailed };

/// Access to the reset cause and to the abnormal-reset counter kept across
/// resets. The counter belongs to the running image: the count of another
/// image reads as zero. The reads change nothing; storeAbnormalCount is the
/// only writer.
// uses-cert: stamp GOLD D498-9C2A-4F09-0458
class IResetHistory {
public:
    /// Lets the concrete history release its resources.
    virtual ~IResetHistory() = default;

    /// Cause of the reset that started the current boot.
    [[nodiscard]] virtual ResetKind lastReset() const noexcept = 0;

    /// Abnormal resets in a row, as last stored, or the reason the stored
    /// counter could not be read.
    [[nodiscard]] virtual std::expected<std::uint8_t, HistoryError>
    abnormalCount() const noexcept = 0;

    /// Stores the abnormal-reset counter.
    [[nodiscard]] virtual std::expected<void, HistoryError>
    storeAbnormalCount(std::uint8_t count) noexcept = 0;
};

}  // namespace boot
