// uses-cert: stamp-file GOLD 6584-65B1-2EFD-3F07
/// @file
/// Which source is really connected to the output.
#pragma once

#include <atomic>
#include <cstdint>
#include <expected>

#include "svc/audio_source.hpp"
#include "svc/source_ports.hpp"

namespace svc {

/// What is applied to the DSP. After a power-on it first needs the start-up
/// volume (VolumeDue), then the route (Pending); a routed source may still
/// wait for its profile (ProfilePending).
enum class RouteState : std::uint8_t {
    VolumeDue,
    Pending,
    ProfilePending,
    Routed,
};

/// The one owner of the route and profile ports: it keeps the chosen source
/// and whether the DSP really has it, with its sound.
// uses-cert: stamp GOLD 41D2-EB7A-E071-73FB
class RouteKeeper {
public:
    /// Nothing is routed yet. The ports must outlive this.
    RouteKeeper(ISourceRoute& route, ISourceProfile& profile,
                AudioSource initial);

    /// The chosen source; safe to read from any task.
    // uses-cert: stamp GOLD 443A-ACFE-6AA8-2032
    [[nodiscard]] AudioSource current() const noexcept { return current_; }

    /// The radio band last routed, FM before any; safe from any task.
    // uses-cert: stamp GOLD A866-E7D6-A009-618C
    [[nodiscard]] AudioSource lastRadio() const noexcept { return lastRadio_; }

    /// What the DSP has.
    // uses-cert: stamp GOLD B739-E2A3-A217-3C6E
    [[nodiscard]] RouteState state() const noexcept { return state_; }

    /// True when exactly this source is routed.
    [[nodiscard]] bool holds(AudioSource source) const noexcept;

    /// Forgets route and volume: the DSP was powered again.
    // uses-cert: stamp GOLD 0F10-44A5-949E-71D1
    void expire() noexcept { state_ = RouteState::VolumeDue; }

    /// Forgets the route, so that it is written again.
    void suspend() noexcept;

    /// The start-up volume is set; the route is still to write.
    // uses-cert: stamp GOLD C450-C75B-0046-5A10
    void volumeApplied() noexcept { state_ = RouteState::Pending; }

    /// Routes the target and applies its profile; when the route is refused
    /// writes the current source again, as the DSP may have taken part of
    /// the change.
    [[nodiscard]] std::expected<void, SourceError> route(AudioSource target);

private:
    /// Applies the profile of the routed source.
    [[nodiscard]] std::expected<void, SourceError> shape();

    /// Writes the current source back after a refused route.
    void restore();

    ISourceRoute& route_;
    ISourceProfile& profile_;
    std::atomic<AudioSource> current_;
    std::atomic<AudioSource> lastRadio_;
    RouteState state_{RouteState::VolumeDue};
};

}  // namespace svc
