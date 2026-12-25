// uses-cert: stamp-file GOLD 7E8A-3B0C-07B7-454A
/// @file
/// Writes of the shared history.

#include "power/history_cell.hpp"

namespace power {

// uses-cert: stamp GOLD 3899-1322-8B64-5B4B
void HistoryCell::push(UptimeMinute minute, const ElectricalSample& sample)
{
    const std::lock_guard lock{mutex_};
    history_.push(minute, sample);
}

// uses-cert: stamp GOLD 077F-3374-7BE4-BCCB
void HistoryCell::noteUsb()
{
    const std::lock_guard lock{mutex_};
    history_.noteUsb();
}

}  // namespace power
