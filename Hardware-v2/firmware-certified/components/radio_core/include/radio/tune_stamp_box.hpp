// uses-cert: stamp-file GOLD B24B-DC6C-7433-81D5
/// @file
/// The last tune as the radio task records it, safe to read from any task.
#pragma once

#include <cstddef>
#include <mutex>
#include <optional>

#include "core/monotonic_clock.hpp"
#include "radio/radio_command.hpp"
#include "radio/radio_error.hpp"
#include "radio/tune_stamp.hpp"

namespace radio {

/// Keeps the stamp of the last tune that worked: a TuneFm or TuneDab, or a
/// tune the radio made by itself at the end of a scan (SelfTunes). Only
/// the radio task writes, after each command; any task may read
/// lastTune().
// uses-cert: stamp GOLD C523-870F-6B16-E8BA
class TuneStampBox final : public ITuneSource {
public:
    /// The clock of the stamps and of their age; it must outlive the box.
    explicit TuneStampBox(const core::IMonotonicClock& clock) noexcept;

    /// Stamps the command with the instant of now when it is a tune and
    /// its outcome is a success; leaves the last stamp otherwise.
    void note(const RadioCommand& command, const RadioStatus& outcome);

    /// Stamps a tune of the radio, with the automatic capacitor and the
    /// instant of now, when their count (RadioPublications::selfTunes) is
    /// not the one seen last; leaves the last stamp otherwise.
    void noteSelfTunes(std::size_t count);

    /// See the interface.
    [[nodiscard]] std::optional<TuneAge> lastTune() const override;

private:
    /// Stamps now with this capacitor.
    void stamp(AntennaCapacitor capacitor);

    const core::IMonotonicClock& clock_;
    mutable std::mutex mutex_;
    std::optional<TuneStamp> stamp_{};
    // Only the radio task reads and writes it.
    std::size_t selfTunes_ = 0;
};

}  // namespace radio
