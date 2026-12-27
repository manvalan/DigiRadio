// uses-cert: stamp-file GOLD 7EA9-628B-3A23-B93F
/// @file
/// The last tune as the radio task records it, safe to read from any task.
#pragma once

#include <mutex>
#include <optional>

#include "core/monotonic_clock.hpp"
#include "radio/radio_command.hpp"
#include "radio/radio_error.hpp"
#include "radio/tune_stamp.hpp"

namespace radio {

/// Keeps the stamp of the last tune that worked (TuneFm, TuneDab). Only the
/// radio task writes, after each command; any task may read lastTune().
// uses-cert: stamp GOLD CEC5-EEF3-0C38-7B92
class TuneStampBox final : public ITuneSource {
public:
    /// The clock of the stamps and of their age; it must outlive the box.
    explicit TuneStampBox(const core::IMonotonicClock& clock) noexcept;

    /// Stamps the command with the instant of now when it is a tune and
    /// its outcome is a success; leaves the last stamp otherwise.
    void note(const RadioCommand& command, const RadioStatus& outcome);

    /// See the interface.
    [[nodiscard]] std::optional<TuneAge> lastTune() const override;

private:
    const core::IMonotonicClock& clock_;
    mutable std::mutex mutex_;
    std::optional<TuneStamp> stamp_{};
};

}  // namespace radio
