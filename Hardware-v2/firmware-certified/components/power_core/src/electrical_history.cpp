// uses-cert: stamp-file GOLD 72DC-6580-7343-87BF
/// @file
/// The ring of the samples.

#include "power/electrical_history.hpp"

#include <algorithm>
#include <cstdint>

namespace power {

// uses-cert: stamp GOLD 1781-F10A-D2DB-31D1
void ElectricalHistory::push(
    UptimeMinute minute, const ElectricalSample& sample) noexcept
{
    ElectricalSample& slot = samples_[next_];
    slot = sample;
    slot.minute = SampleMinute{static_cast<std::uint16_t>(minute.value())};
    newest_ = minute;
    next_ = (next_ + 1) % samples_.size();
    count_ = std::min(count_ + 1, samples_.size());
}

// uses-cert: stamp GOLD 3B40-4DF0-558A-4F99
void ElectricalHistory::noteUsb() noexcept
{
    if (count_ == 0) {
        return;
    }
    SampleFlags& flags = samples_[slotOf(count_ - 1)].flags;
    flags.set(SampleFlag::VbusRead);
    flags.set(SampleFlag::VbusPresent);
}

// uses-cert: stamp GOLD A46D-4A5E-4D37-6982
std::size_t ElectricalHistory::size() const noexcept
{
    return count_;
}

// uses-cert: stamp GOLD C368-CC14-BD38-2DB3
const ElectricalSample& ElectricalHistory::at(
    std::size_t index) const noexcept
{
    return samples_[slotOf(index)];
}

// uses-cert: stamp GOLD 8546-EDBB-2CF3-443C
std::optional<ElectricalSample> ElectricalHistory::latest() const noexcept
{
    if (count_ == 0) {
        return std::nullopt;
    }
    return at(count_ - 1);
}

// uses-cert: stamp GOLD E018-4A20-3EEB-02A9
UptimeMinute ElectricalHistory::minuteAt(std::size_t index) const noexcept
{
    const auto age = static_cast<std::uint16_t>(
        newest_.value() - at(index).minute.value());
    return UptimeMinute{newest_.value() - age};
}

// uses-cert: stamp GOLD 5310-8CCE-D49E-ED72
std::size_t ElectricalHistory::since(UptimeMinute from) const noexcept
{
    std::size_t place = 0;
    while (place < count_ && minuteAt(place) < from) {
        ++place;
    }
    return place;
}

// uses-cert: stamp GOLD 4704-B4C8-7FEA-E3FB
std::size_t ElectricalHistory::slotOf(std::size_t index) const noexcept
{
    return (next_ + samples_.size() - count_ + index) % samples_.size();
}

}  // namespace power
