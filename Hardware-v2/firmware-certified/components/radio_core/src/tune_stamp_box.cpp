// uses-cert: stamp-file GOLD 73A9-99BD-655E-AEBF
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

// uses-cert: stamp GOLD 54A9-432D-7826-1D1F
TuneStampBox::TuneStampBox(const core::IMonotonicClock& clock) noexcept
    : clock_(clock)
{
}

// uses-cert: stamp GOLD 0DAA-37DD-758E-A315
void TuneStampBox::note(const RadioCommand& command,
                        const RadioStatus& outcome)
{
    const auto capacitor = capacitorOfTune(command);
    if (!outcome || !capacitor) {
        return;
    }
    stamp(*capacitor);
}

// uses-cert: stamp GOLD DA91-EC30-7DD6-5690
void TuneStampBox::noteSelfTunes(std::size_t count)
{
    if (count == selfTunes_) {
        return;
    }
    selfTunes_ = count;
    stamp(AntennaCapacitor::automatic());
}

// uses-cert: stamp GOLD BB06-14C0-488B-67AF
void TuneStampBox::stamp(AntennaCapacitor capacitor)
{
    const TuneStamp stamp{clock_.now(), capacitor};
    const std::lock_guard lock(mutex_);
    stamp_ = stamp;
}

// uses-cert: stamp GOLD 0921-9F34-16C9-28E7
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
