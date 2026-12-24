// uses-cert: stamp-file GOLD 614B-24BE-A995-3C54
/// @file
/// The playback memory behind a mutex, for the tasks that share it.
#pragma once

#include <cstdint>
#include <expected>
#include <mutex>

#include "core/point.hpp"
#include "core/unit_ranges.hpp"
#include "svc/key_value_store.hpp"
#include "svc/listener_choice.hpp"
#include "svc/playback_memory.hpp"
#include "svc/playback_view.hpp"

namespace svc_shell {

/// svc::PlaybackMemory made safe between the HTTP and the services tasks.
// uses-cert: stamp GOLD 77DE-A50C-BCE4-E69D
class LockedPlaybackMemory final : public svc::IListenerChoice,
                                   public svc::IPlaybackView {
public:
    /// Starts from the default state. The store must outlive the memory.
    explicit LockedPlaybackMemory(svc::IKeyValueStore& store);

    /// As svc::PlaybackMemory::load.
    [[nodiscard]] std::expected<void, svc::PlaybackLoadError> load();

    /// As svc::PlaybackMemory::tick.
    [[nodiscard]] std::expected<void, svc::StoreError> tick(
        core::Instant<core::ms> now);

    /// Takes the station at once; it is written later.
    [[nodiscard]] std::expected<void, svc::PlaybackError> chooseStation(
        const svc::TuneTarget& target, core::Instant<core::ms> now) override;

    /// Takes the volume at once; it is written later.
    [[nodiscard]] std::expected<void, svc::PlaybackError> chooseVolume(
        core::VolumeLevel volume, core::Instant<core::ms> now) override;

    /// Takes the source at once; it is written later.
    [[nodiscard]] std::expected<void, svc::PlaybackError> chooseSource(
        svc::AudioSource source, core::Instant<core::ms> now) override;

    /// A copy of the state that is playing.
    [[nodiscard]] svc::PlaybackState current() const override;

    /// The last load and the last write.
    [[nodiscard]] svc::PlaybackStatus status() const override;

private:
    svc::PlaybackMemory memory_;
    mutable std::mutex mutex_;
};

}  // namespace svc_shell
