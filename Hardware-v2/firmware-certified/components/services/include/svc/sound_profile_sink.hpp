// uses-cert: stamp-file GOLD 4C0D-773D-F48F-C5F2
/// @file
/// Port that writes a sound profile into the DSP.
#pragma once

#include <cstdint>
#include <expected>

#include "core/sound_profile.hpp"
#include "svc/profiled_source.hpp"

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
};

/// Writes a whole profile. It is called with the source mutex held, from the
/// tasks that change the source or the profile.
// uses-cert: stamp GOLD D58F-27BD-18FE-DAC5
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
