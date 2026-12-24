// uses-cert: stamp-file GOLD 1086-FE65-026D-0304
/// @file
/// Count of the boots that followed a brownout, kept across resets and shown
/// by the health card. It decides nothing: a brownout is a power event.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "boot/reset_history.hpp"

namespace boot {

/// Access to the brownout counter kept across resets, next to the counter of
/// the boot guard. It counts events of the power supply, so it belongs to the
/// board and not to the running image. A counter never stored reads as zero.
// uses-cert: stamp GOLD F989-8E60-BEBC-2872
class IBrownoutLog {
public:
    /// Lets the concrete log release its resources.
    virtual ~IBrownoutLog() = default;

    /// Brownouts counted so far, or the reason they could not be read.
    [[nodiscard]] virtual std::expected<std::uint8_t, HistoryError>
    brownoutCount() const noexcept = 0;

    /// Stores the brownout counter.
    [[nodiscard]] virtual std::expected<void, HistoryError>
    storeBrownoutCount(std::uint8_t count) noexcept = 0;
};

/// Counts the brownouts, once per boot, and keeps the count for the readers
/// of the health card, which then never reach the storage. recordBoot() runs
/// before the HTTP server starts. The count stops at the largest value it
/// holds. A failure of the counter is no failure of the boot: it never
/// rejects an image nor changes where the board starts.
// uses-cert: stamp GOLD 84B9-1B34-3563-DAFA
class BrownoutTally {
public:
    /// Reads the counter and, after a brownout, stores one more.
    void recordBoot(const IResetHistory& resets, IBrownoutLog& log) noexcept;

    /// Brownouts stored at this boot; empty before recordBoot() and when the
    /// counter could not be read, so that no made-up count is shown.
    [[nodiscard]] std::optional<std::uint8_t> count() const noexcept;

private:
    std::optional<std::uint8_t> count_;
};

/// What the start counts a brownout with, passed as one object.
// uses-cert: stamp GOLD 7BF7-0D05-A985-F4B2
struct BrownoutSources {
    /// Cause of the reset that started the boot.
    const IResetHistory& resets;
    /// Persistent brownout counter.
    IBrownoutLog& log;
    /// Where the count of this boot is kept.
    BrownoutTally& tally;
};

}  // namespace boot
