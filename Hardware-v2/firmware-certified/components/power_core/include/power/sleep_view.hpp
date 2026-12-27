// uses-cert: stamp-file GOLD 28F8-13B5-25EF-D360
/// @file
/// The sleep as the health reads it, from another task
/// (tasto-lungo-sonno.md, P8).
#pragma once

#include <atomic>

#include "power/sleep_types.hpp"

namespace power {

/// Reads the sleep as the health shows it. Changes nothing.
// uses-cert: stamp GOLD EEAE-38D5-65C2-56DA
class ISleepView {
public:
    /// Implementations are released through this interface.
    virtual ~ISleepView() = default;

    /// The sleep now.
    [[nodiscard]] virtual SleepView sleepView() const noexcept = 0;
};

/// Where the coordinator publishes the sleep on its task and the health
/// reads it on its own.
// uses-cert: stamp GOLD 361A-18B9-4885-16B7
class SleepViewCell final : public ISleepView {
public:
    /// Replaces what is shown.
    // uses-cert: stamp GOLD E4CB-3A93-EF60-02F1
    void publish(const SleepView& view) noexcept { view_.store(view); }

    /// What was published last; awake with no refusal before that.
    // uses-cert: stamp GOLD B018-62A1-37E0-1E9E
    [[nodiscard]] SleepView sleepView() const noexcept override
    {
        return view_.load();
    }

private:
    std::atomic<SleepView> view_{SleepView{}};
};

}  // namespace power
