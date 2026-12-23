// uses-cert: stamp-file GOLD 0585-989A-78F4-E492
/// @file
/// Takes the durations where they happen and keeps them for any reader.
#pragma once

#include <cstdint>
#include <mutex>
#include <optional>

#include "storage/fs_timings.hpp"
#include "storage/yield.hpp"

namespace storage {

/// A reading of the clock, taken when something started.
enum class ClockMark : std::uint32_t {};

/// The measures of one boot. Safe between tasks; its lock is never held
/// while the measured work runs.
// uses-cert: stamp GOLD F97C-6EE7-AB23-70E8
class FsTimingRecorder {
public:
    /// The clock must outlive the recorder.
    // uses-cert: stamp GOLD 0776-0E34-6013-C682
    explicit FsTimingRecorder(const IClock& clock) noexcept : clock_{clock}
    {
    }

    /// Now, to measure from.
    [[nodiscard]] ClockMark mark() const;

    /// A mount that started at the mark is over.
    void mounted(ClockMark began);

    /// An erase of one block that started at the mark is over.
    void blockErased(ClockMark began);

    /// A format that started at the mark is complete.
    void formatRan(ClockMark began);

    /// The result is published: ends the stretch after the last erased
    /// block. Nothing happens when no block was erased since the last call.
    void settled();

    /// What was measured so far.
    [[nodiscard]] FsTimings read() const;

private:
    /// Time from the mark to now; right across a wrap of the clock.
    [[nodiscard]] core::Delay<core::ms> since(ClockMark began) const;

    const IClock& clock_;
    mutable std::mutex lock_;
    FsTimings timings_;
    std::optional<ClockMark> lastBlockEnd_;
};

}  // namespace storage
