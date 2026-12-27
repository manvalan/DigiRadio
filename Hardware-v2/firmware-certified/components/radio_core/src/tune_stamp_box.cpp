// uses-cert: stamp-file GOLD 126B-6A9B-742A-67F1
/// @file
/// The stamp of the last tune.

#include "radio/tune_stamp_box.hpp"

#include <variant>

namespace radio {

namespace {

/// The capacitor of a tune command; empty for the other commands.
// uses-cert: stamp GOLD D180-EAE7-3AA7-0B26
std::optional<AntennaCapacitor> capacitorOfTune(const RadioCommand& command)
{
    if (const auto* fm = std::get_if<command::TuneFm>(&command)) {
        return fm->capacitor;
    }
    if (const auto* dab = std::get_if<command::TuneDab>(&command)) {
        return dab->capacitor;
    }
    return std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD 7766-92B8-D159-95F2
TuneStampBox::TuneStampBox(const core::IMonotonicClock& clock) noexcept
    : clock_(clock)
{
}

// uses-cert: stamp GOLD BABA-7F2B-D041-44F7
void TuneStampBox::note(const RadioCommand& command,
                        const RadioStatus& outcome)
{
    const auto capacitor = capacitorOfTune(command);
    if (!outcome || !capacitor) {
        return;
    }
    const TuneStamp stamp{clock_.now(), *capacitor};
    const std::lock_guard lock(mutex_);
    stamp_ = stamp;
}

// uses-cert: stamp GOLD C062-8745-85E9-30FF
std::optional<TuneAge> TuneStampBox::lastTune() const
{
    const core::Instant<core::ms> now = clock_.now();
    const std::lock_guard lock(mutex_);
    if (!stamp_) {
        return std::nullopt;
    }
    return TuneAge{stamp_->capacitor, now - stamp_->at};
}

}  // namespace radio
