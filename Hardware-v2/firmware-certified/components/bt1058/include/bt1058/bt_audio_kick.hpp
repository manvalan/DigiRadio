// uses-cert: stamp-file GOLD 1111-5C76-5B37-27A0
/// @file
/// Asks for the audio again while a speaker stays connected without it.
#pragma once

#include <cstdint>
#include <optional>

#include "bt1058/a2dp_tracker.hpp"
#include "bt1058/bt_job_run.hpp"
#include "core/point.hpp"

namespace bt1058 {

/// In state connected, AT+A2DPAUDIO=1 every kBtAudioKickPeriodMs, at most
/// kBtAudioKicks times for one connection.
// uses-cert: stamp GOLD 0349-D363-890F-2892
class BtAudioKick {
public:
    /// Follows the state of the module.
    void tick(core::Instant<core::ms> now, A2dpState state) noexcept;

    /// The line to write now, when there is one.
    [[nodiscard]] std::optional<BtJobLine> nextLine(
        core::Instant<core::ms> now) const noexcept;

    /// Records that the line was written.
    void markSent(core::Instant<core::ms> now) noexcept;

private:
    A2dpState state_ = A2dpState::Unknown;
    std::optional<core::Instant<core::ms>> since_;
    std::uint32_t kicks_ = 0;
};

}  // namespace bt1058
