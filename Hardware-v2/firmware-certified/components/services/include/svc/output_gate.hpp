// uses-cert: stamp-file GOLD FC40-A167-BAE2-0978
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
// uses-cert: stamp GOLD 16AE-A3F9-5D7A-7EEF
class OutputGate {
public:
    /// Starts audible. The mute must outlive this.
    // uses-cert: stamp GOLD 33E8-1FBC-790D-49CE
    explicit OutputGate(IMute& mute) : mute_(mute) {}

    /// Mutes; from here on the output may be muted, whatever the answer.
    [[nodiscard]] std::expected<void, SourceError> close();

    /// Unmutes, unless in standby.
    [[nodiscard]] std::expected<void, SourceError> open();

    /// Unmutes only an output that may have been left muted.
    [[nodiscard]] std::expected<void, SourceError> openIfLeftMuted();

    /// Keeps the output, already muted, shut until endStandby.
    // uses-cert: stamp GOLD 284E-3156-8B05-6DF6
    void holdStandby() noexcept { sound_ = OutputSound::Standby; }

    /// Ends standby; the output is still muted.
    // uses-cert: stamp GOLD CFBE-9494-6E05-3418
    void endStandby() noexcept { sound_ = OutputSound::MaybeMuted; }

    /// Drops a standby that the power-on of the DSP has undone.
    void forgetStandby() noexcept;

    /// True between holdStandby and the end of standby.
    // uses-cert: stamp GOLD 352C-A663-6556-B68C
    [[nodiscard]] bool inStandby() const noexcept
    {
        return sound_ == OutputSound::Standby;
    }

private:
    IMute& mute_;
    OutputSound sound_{OutputSound::Audible};
};

}  // namespace svc
