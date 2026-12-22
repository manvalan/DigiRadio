// uses-cert: stamp-file GOLD 6A8A-FCAC-A32A-C889
/// @file
/// Port through which the restore brings the source back.
#pragma once

#include <cstdint>
#include <expected>

#include "svc/audio_source.hpp"

namespace svc {

/// Why the source was not brought back.
enum class SourceResumeError : std::uint8_t {
    /// This source cannot be selected now or ever.
    Unavailable,
    /// The switch did not succeed; it can be tried again.
    Failed,
};

/// What the restore needs from the source selection. The selection owns the
/// mute: it unmutes only after the start-up volume is applied.
// uses-cert: stamp GOLD A388-8BF0-F54A-4888
class ISourceResume {
public:
    /// Lets the concrete selection release its resources.
    virtual ~ISourceResume() = default;

    /// Writes again what a new power cycle of the analog supply lost.
    [[nodiscard]] virtual std::expected<void, SourceResumeError> sync() = 0;

    /// Selects the source.
    [[nodiscard]] virtual std::expected<void, SourceResumeError> select(
        AudioSource source) = 0;

    /// The radio band selected last.
    [[nodiscard]] virtual AudioSource lastRadio() const = 0;
};

}  // namespace svc
