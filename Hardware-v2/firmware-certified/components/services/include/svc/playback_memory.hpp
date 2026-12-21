// uses-cert: stamp-file GOLD C9B0-4243-E484-4F8A
/// @file
/// The playback state in RAM, written to storage only after a quiet time.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

#include "svc/playback_state.hpp"

namespace svc {

/// Where the stored form of the state is written.
// uses-cert: stamp GOLD 7431-553E-7DBB-0D77
class IPlaybackSink {
public:
    virtual ~IPlaybackSink() = default;

    /// Replaces the stored bytes.
    virtual std::expected<void, PlaybackError> write(
        std::span<const std::uint8_t> bytes) = 0;
};

/// Remembers what is playing without wearing the flash.
// uses-cert: stamp GOLD 945F-DD8D-DEC0-03E0
class PlaybackMemory {
public:
    /// Starts from the default state.
    explicit PlaybackMemory(IPlaybackSink& sink);

    /// Takes the stored state, or the defaults when there is no usable one.
    void restore(const std::optional<std::vector<std::uint8_t>>& stored);

    /// Takes the new state at once; it is written later.
    void change(const PlaybackState& state, std::uint32_t nowMs);

    /// Writes the change once it has been quiet for long enough.
    void tick(std::uint32_t nowMs);

    /// The state that is playing.
    [[nodiscard]] const PlaybackState& current() const noexcept;

private:
    IPlaybackSink& sink_;
    PlaybackState current_;
    std::optional<std::uint32_t> unsavedSinceMs_;
};

}  // namespace svc
