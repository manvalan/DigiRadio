// uses-cert: stamp-file GOLD C1E1-F43A-F6AD-CD53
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
// uses-cert: stamp GOLD 115B-BACD-2565-2A5D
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
