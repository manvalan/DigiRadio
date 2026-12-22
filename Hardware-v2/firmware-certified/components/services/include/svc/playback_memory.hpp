// uses-cert: stamp-file GOLD DE95-875F-1190-1073
/// @file
/// The playback state in RAM, written to storage only after a quiet time.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <vector>

#include "svc/key_value_store.hpp"
#include "svc/listener_choice.hpp"
#include "svc/playback_state.hpp"
#include "svc/playback_status.hpp"
#include "svc/playback_view.hpp"

namespace svc {

/// Remembers what is playing without wearing the flash.
// uses-cert: stamp GOLD 8AF6-20AE-3706-129B
class PlaybackMemory final : public IListenerChoice, public IPlaybackView {
public:
    /// Starts from the default state. The store must outlive the memory.
    explicit PlaybackMemory(IKeyValueStore& store);

    /// Takes the stored state at the start-up volume. A key that holds
    /// nothing gives the defaults; so does a state that cannot be taken,
    /// with the reason. Never writes.
    [[nodiscard]] std::expected<void, PlaybackLoadError> load();

    /// Takes the station at once; it is written later.
    [[nodiscard]] std::expected<void, PlaybackError> chooseStation(
        const TuneTarget& target, std::uint32_t nowMs) override;

    /// Takes the volume at once; it is written later.
    [[nodiscard]] std::expected<void, PlaybackError> chooseVolume(
        int volumeDb, std::uint32_t nowMs) override;

    /// Takes the source at once; it is written later.
    [[nodiscard]] std::expected<void, PlaybackError> chooseSource(
        AudioSource source, std::uint32_t nowMs) override;

    /// Writes the change once it has been quiet for long enough. A failed
    /// write is reported and tried again after the delay.
    [[nodiscard]] std::expected<void, StoreError> tick(std::uint32_t nowMs);

    /// The state that is playing.
    [[nodiscard]] PlaybackState current() const override;

    /// The last load and the last write.
    [[nodiscard]] PlaybackStatus status() const override;

private:
    /// Takes what the key holds.
    [[nodiscard]] std::expected<void, PlaybackLoadError> adopt(
        const std::optional<std::vector<std::uint8_t>>& stored);

    /// Records why the stored state was not taken.
    [[nodiscard]] std::expected<void, PlaybackLoadError> refuse(
        PlaybackLoadError error);

    /// Takes a valid new state; an equal one is not a change.
    [[nodiscard]] std::expected<void, PlaybackError> take(
        const std::expected<PlaybackState, PlaybackDecodeError>& next,
        std::uint32_t nowMs);

    IKeyValueStore& store_;
    PlaybackState current_;
    std::optional<std::uint32_t> dirtySinceMs_;
    PlaybackStatus status_;
};

}  // namespace svc
