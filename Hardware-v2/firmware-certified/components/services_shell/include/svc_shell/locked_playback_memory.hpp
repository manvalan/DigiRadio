// uses-cert: stamp-file GOLD 2862-AC62-33CD-75D3
/// @file
/// The playback memory behind a mutex, for the tasks that share it.
#pragma once

#include <cstdint>
#include <expected>
#include <mutex>

#include "svc/key_value_store.hpp"
#include "svc/listener_choice.hpp"
#include "svc/playback_memory.hpp"
#include "svc/playback_view.hpp"

namespace svc_shell {

/// svc::PlaybackMemory made safe between the HTTP and the services tasks.
// uses-cert: stamp GOLD 63B2-B9F8-0BD4-C0A5
class LockedPlaybackMemory final : public svc::IListenerChoice,
                                   public svc::IPlaybackView {
public:
    /// Starts from the default state. The store must outlive the memory.
    explicit LockedPlaybackMemory(svc::IKeyValueStore& store);

    /// As svc::PlaybackMemory::load.
    [[nodiscard]] std::expected<void, svc::PlaybackLoadError> load();

    /// As svc::PlaybackMemory::tick.
    [[nodiscard]] std::expected<void, svc::StoreError> tick(
        std::uint32_t nowMs);

    /// Takes the station at once; it is written later.
    [[nodiscard]] std::expected<void, svc::PlaybackError> chooseStation(
        const svc::TuneTarget& target, std::uint32_t nowMs) override;

    /// Takes the volume at once; it is written later.
    [[nodiscard]] std::expected<void, svc::PlaybackError> chooseVolume(
        int volumeDb, std::uint32_t nowMs) override;

    /// Takes the source at once; it is written later.
    [[nodiscard]] std::expected<void, svc::PlaybackError> chooseSource(
        svc::AudioSource source, std::uint32_t nowMs) override;

    /// A copy of the state that is playing.
    [[nodiscard]] svc::PlaybackState current() const override;

    /// The last load and the last write.
    [[nodiscard]] svc::PlaybackStatus status() const override;

private:
    svc::PlaybackMemory memory_;
    mutable std::mutex mutex_;
};

}  // namespace svc_shell
