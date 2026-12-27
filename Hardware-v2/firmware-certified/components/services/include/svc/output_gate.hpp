// uses-cert: stamp-file GOLD BA4E-70D3-CEF1-31F3
/// @file
/// The mute of the audio output, and what can be heard because of it.
#pragma once

#include <cstdint>
#include <expected>

#include "svc/source_ports.hpp"

namespace svc {

/// What can be heard: the output is open, may still be muted by a switch
/// that failed half way, or is held shut by standby.
enum class OutputSound : std::uint8_t { Audible, MaybeMuted, Standby };

/// The one owner of the mute port: a change and standby share the mute. It
/// remembers whether the output may be muted, so that a failed unmute is
/// never forgotten, and never opens in standby.
// uses-cert: stamp GOLD 14EE-F7D2-4260-DDD8
class OutputGate {
public:
    /// Starts audible. The mute must outlive this.
    // uses-cert: stamp GOLD 16A7-73B3-53F3-88BD
    explicit OutputGate(IMute& mute) : mute_(mute) {}

    /// Mutes; from here on the output may be muted, whatever the answer.
    [[nodiscard]] std::expected<void, SourceError> close();

    /// Unmutes, unless in standby. A held sound and a missing supply are
    /// told with their own error, any other failure as UnmuteFailed.
    [[nodiscard]] std::expected<void, SourceError> open();

    /// Unmutes out of standby. While the sound is held the standby stays
    /// and nothing reopens behind it; after any other failure the standby
    /// is over and the output may be muted, for openIfLeftMuted to retry.
    /// Errors as open().
    [[nodiscard]] std::expected<void, SourceError> leaveStandby();

    /// Unmutes only an output that may have been left muted.
    [[nodiscard]] std::expected<void, SourceError> openIfLeftMuted();

    /// Keeps the output, already muted, shut until endStandby.
    // uses-cert: stamp GOLD 501B-16E1-0407-FE2F
    void holdStandby() noexcept { sound_ = OutputSound::Standby; }

    /// Ends standby; the output is still muted.
    // uses-cert: stamp GOLD 2FAC-2FB4-6156-95E9
    void endStandby() noexcept { sound_ = OutputSound::MaybeMuted; }

    /// Drops a standby that the power-on of the DSP has undone.
    void forgetStandby() noexcept;

    /// True between holdStandby and the end of standby.
    // uses-cert: stamp GOLD 2E5E-A159-B3E3-B248
    [[nodiscard]] bool inStandby() const noexcept
    {
        return sound_ == OutputSound::Standby;
    }

private:
    /// Unmutes and, only if it went, notes the output audible.
    [[nodiscard]] std::expected<void, SourceError> unmuteAndNote();

    IMute& mute_;
    OutputSound sound_{OutputSound::Audible};
};

}  // namespace svc
