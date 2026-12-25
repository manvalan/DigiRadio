// uses-cert: stamp-file GOLD 483A-46E9-0128-2725
/// @file
/// The history shared between the task that samples it and the tasks that
/// report it.
#pragma once

#include <mutex>

#include "power/electrical_history.hpp"

namespace power {

/// The one history of the board behind a mutex: it is never copied whole.
// uses-cert: stamp GOLD 904C-3CC0-5A97-E404
class HistoryCell {
public:
    /// Keeps the sample of this minute.
    void push(UptimeMinute minute, const ElectricalSample& sample);

    /// Marks VBUS seen on the latest sample.
    void noteUsb();

    /// Gives the reader the history under the lock; returns what it
    /// returns, which must not point into the history. The reader must be
    /// quick and must not call back into the cell.
    template <typename Reader>
    // uses-cert: stamp GOLD D4B2-6AAA-366D-9029
    [[nodiscard]] auto read(const Reader& reader) const
    {
        const std::lock_guard lock{mutex_};
        return reader(history_);
    }

private:
    mutable std::mutex mutex_;
    ElectricalHistory history_;
};

}  // namespace power
