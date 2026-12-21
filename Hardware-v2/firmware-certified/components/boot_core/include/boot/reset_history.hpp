// uses-cert: stamp-file GOLD 2595-6BFB-680C-497E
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

/// Reasons why the reset history refuses to store a value.
enum class HistoryError { WriteFailed };

/// Access to the reset cause and to the abnormal-reset counter kept across
/// resets. The reads change nothing; storeAbnormalCount is the only writer.
// uses-cert: stamp GOLD 1C59-CE96-B989-7933
class IResetHistory {
public:
    /// Lets the concrete history release its resources.
    virtual ~IResetHistory() = default;

    /// Cause of the reset that started the current boot.
    [[nodiscard]] virtual ResetKind lastReset() const noexcept = 0;

    /// Abnormal resets in a row, as last stored.
    [[nodiscard]] virtual std::uint8_t abnormalCount() const noexcept = 0;

    /// Stores the abnormal-reset counter.
    [[nodiscard]] virtual std::expected<void, HistoryError>
    storeAbnormalCount(std::uint8_t count) noexcept = 0;
};

}  // namespace boot
