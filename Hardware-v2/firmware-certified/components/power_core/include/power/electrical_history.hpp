// uses-cert: stamp-file GOLD 27BE-75D0-8989-1535
/// @file
/// The last 12 hours, one sample a minute, in a fixed ring in RAM.
#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "power/electrical_constants.hpp"
#include "power/electrical_sample.hpp"

namespace power {

/// A ring of kHistorySamples; the newest sample drops the oldest once it is
/// full. It starts empty at every boot.
// uses-cert: stamp GOLD 92A1-1590-1769-0817
class ElectricalHistory {
public:
    /// Keeps the sample of this minute, which must be after the latest one.
    void push(UptimeMinute minute, const ElectricalSample& sample) noexcept;

    /// Marks that VBUS was seen in the minute of the latest sample, so that
    /// a short plug between two samples does not pass for battery time.
    void noteUsb() noexcept;

    /// Samples kept.
    [[nodiscard]] std::size_t size() const noexcept;

    /// The sample at this place, 0 the oldest; index below size().
    [[nodiscard]] const ElectricalSample& at(std::size_t index)
        const noexcept;

    /// The newest sample; nothing while empty.
    [[nodiscard]] std::optional<ElectricalSample> latest() const noexcept;

    /// The whole minute of the sample at this place.
    [[nodiscard]] UptimeMinute minuteAt(std::size_t index) const noexcept;

    /// Place of the first sample of that minute or later; size() if none.
    [[nodiscard]] std::size_t since(UptimeMinute from) const noexcept;

private:
    /// Place in the array of the sample at this place of the history.
    [[nodiscard]] std::size_t slotOf(std::size_t index) const noexcept;

    std::array<ElectricalSample, kHistorySamples> samples_{};
    std::size_t next_{0};
    std::size_t count_{0};
    UptimeMinute newest_{0};
};

}  // namespace power
