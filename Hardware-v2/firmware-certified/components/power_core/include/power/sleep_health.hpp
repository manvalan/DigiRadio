// uses-cert: stamp-file GOLD 2051-05FB-C656-763A
/// @file
/// The three sleep members of the power member of the health card
/// (tasto-lungo-sonno.md, §5 and P8).
#pragma once

#include "boot/json_writer.hpp"
#include "power/sleep_record.hpp"
#include "power/sleep_view.hpp"

namespace power {

/// Writes sleep (announced or stopping, null while awake), sleep_refused
/// (the last refusal, null if none) and sleep_return (sleep,
/// sleep_prepare_failed or sleep_battery_critical: why the radio came back
/// before this boot, null after any other start).
// uses-cert: stamp GOLD 25F9-46D8-2695-DF03
class SleepHealth {
public:
    /// Reads the view and the record, which must outlive it.
    SleepHealth(const ISleepView& view, const ISleepRecord& record) noexcept;

    /// Adds the three members to the object.
    void write(boot::JsonObjectBuilder& json) const;

private:
    const ISleepView& view_;
    const ISleepRecord& record_;
};

}  // namespace power
