// uses-cert: stamp-file GOLD DB2A-FBF1-6667-F5E3
/// @file
/// The last power status, shared between the task that polls the chips and
/// the tasks that report it.
#pragma once

#include <mutex>

#include "power/power_observers.hpp"
#include "power/power_status.hpp"

namespace power {

/// Keeps a copy of the status of the last round. onRound() runs in the task
/// of the monitor; latest() may run in any task. No reader touches a bus.
// uses-cert: stamp GOLD 3F89-5A61-05CE-4698
class PowerStatusCell final : public IPowerStatusObserver {
public:
    /// Replaces the copy.
    void onRound(const PowerStatus& status) override;

    /// The status of the last round; all Unknown before the first.
    [[nodiscard]] PowerStatus latest() const;

private:
    mutable std::mutex mutex_;
    PowerStatus last_;
};

}  // namespace power
