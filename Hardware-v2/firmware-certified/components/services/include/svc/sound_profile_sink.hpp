// uses-cert: stamp-file GOLD 3FCE-9D96-2B3D-9554
/// @file
/// Port that writes a sound profile into the DSP.
#pragma once

#include <cstdint>
#include <expected>
#include <utility>

#include "core/sound_profile.hpp"
#include "svc/profiled_source.hpp"
#include "svc/source_ports.hpp"

namespace svc {

/// Why a profile was not written.
enum class SinkError : std::uint8_t {
    /// The analog supply is off; the port never switches it on.
    AnalogOff,
    /// The DSP is not running.
    NotReady,
    /// No answer in time: the outcome is unknown.
    Timeout,
    /// The bus failed.
    Failed,
    /// The DSP refused the values.
    Rejected,
    /// The sound is held and the values were not written: nothing moved.
    /// One value for each reason, last, in the order of SourceError.
    HeldStopping,
    HeldSleepFade,
    HeldDspDownload,
    HeldOta,
    HeldRestart,
    HeldStandby,
};

static_assert(std::to_underlying(SinkError::HeldStandby)
                      - std::to_underlying(SinkError::HeldStopping)
                  == std::to_underlying(SourceError::HeldStandby)
                      - std::to_underlying(SourceError::HeldStopping),
              "a held sink names the reasons of a held source");

/// Whether the failure is a held sound.
// uses-cert: stamp GOLD 37A0-1BE5-A0B6-3DAC
[[nodiscard]] constexpr bool isHeld(SinkError error) noexcept
{
    return error >= SinkError::HeldStopping;
}

/// Writes a whole profile. It is called with the source mutex held, from the
/// tasks that change the source or the profile.
// uses-cert: stamp GOLD 4DC0-D2A2-5891-16A4
class ISoundProfileSink {
public:
    /// Lets the concrete sink release its resources.
    virtual ~ISoundProfileSink() = default;

    /// Makes the profile of the source the one that sounds. The level is
    /// relative to the calibration of the input of the source.
    [[nodiscard]] virtual std::expected<void, SinkError> apply(
        ProfiledSource source, const core::SoundProfile& profile) = 0;
};

}  // namespace svc
