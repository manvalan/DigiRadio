// uses-cert: stamp-file GOLD 0FDA-4A81-AB01-EDC5
/// @file
/// The playback state in RAM, written to storage only after a quiet time.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <vector>

#include "svc/key_value_store.hpp"
#include "svc/playback_state.hpp"
#include "svc/playback_status.hpp"

namespace svc {

/// Remembers what is playing without wearing the flash.
// uses-cert: stamp GOLD 89D3-350B-81C9-2069
class PlaybackMemory {
public:
    /// Starts from the default state. The store must outlive the memory.
    explicit PlaybackMemory(IKeyValueStore& store);

    /// Takes the stored state at the start-up volume. A key that holds
    /// nothing gives the defaults; so does a state that cannot be taken,
    /// with the reason. Never writes.
    [[nodiscard]] std::expected<void, PlaybackLoadError> load();

    /// Takes the new state at once; it is written later.
    void change(const PlaybackState& state, std::uint32_t nowMs);

    /// Writes the change once it has been quiet for long enough. A failed
    /// write is reported and tried again after the delay.
    [[nodiscard]] std::expected<void, StoreError> tick(std::uint32_t nowMs);

    /// The state that is playing.
    [[nodiscard]] const PlaybackState& current() const noexcept;

    /// The last load and the last write.
    [[nodiscard]] PlaybackStatus status() const noexcept;

private:
    /// Takes what the key holds.
    [[nodiscard]] std::expected<void, PlaybackLoadError> adopt(
        const std::optional<std::vector<std::uint8_t>>& stored);

    /// Records why the stored state was not taken.
    [[nodiscard]] std::expected<void, PlaybackLoadError> refuse(
        PlaybackLoadError error);

    IKeyValueStore& store_;
    PlaybackState current_;
    std::optional<std::uint32_t> dirtySinceMs_;
    PlaybackStatus status_;
};

}  // namespace svc
