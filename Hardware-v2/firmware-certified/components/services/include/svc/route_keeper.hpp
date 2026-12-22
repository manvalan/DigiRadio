// uses-cert: stamp-file GOLD 1BB4-49A5-C388-756E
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
/// volume (VolumeDue), then the route (Pending).
enum class RouteState : std::uint8_t { VolumeDue, Pending, Routed };

/// The one owner of the route port: it keeps the chosen source and whether
/// the DSP really has it.
// uses-cert: stamp GOLD 3E42-927C-A3A7-315A
class RouteKeeper {
public:
    /// Nothing is routed yet. The route must outlive this.
    RouteKeeper(ISourceRoute& route, AudioSource initial);

    /// The chosen source; safe to read from any task.
    // uses-cert: stamp GOLD E9BD-27AF-C69F-AC34
    [[nodiscard]] AudioSource current() const noexcept { return current_; }

    /// The radio band last routed, FM before any; safe from any task.
    // uses-cert: stamp GOLD 2597-39F1-BA66-A9B0
    [[nodiscard]] AudioSource lastRadio() const noexcept { return lastRadio_; }

    /// What the DSP has.
    // uses-cert: stamp GOLD F2BF-A51D-99AA-6785
    [[nodiscard]] RouteState state() const noexcept { return state_; }

    /// True when exactly this source is routed.
    [[nodiscard]] bool holds(AudioSource source) const noexcept;

    /// Forgets route and volume: the DSP was powered again.
    // uses-cert: stamp GOLD B5B7-9A26-994F-0119
    void expire() noexcept { state_ = RouteState::VolumeDue; }

    /// Forgets the route, so that it is written again.
    void suspend() noexcept;

    /// The start-up volume is set; the route is still to write.
    // uses-cert: stamp GOLD 58AB-0B16-FBDD-5FCB
    void volumeApplied() noexcept { state_ = RouteState::Pending; }

    /// Routes the target; when refused writes the current source again, as
    /// the DSP may have taken part of the change.
    [[nodiscard]] std::expected<void, SourceError> route(AudioSource target);

private:
    /// Records a source the DSP has taken.
    void accept(AudioSource source) noexcept;

    ISourceRoute& route_;
    std::atomic<AudioSource> current_;
    std::atomic<AudioSource> lastRadio_;
    RouteState state_{RouteState::VolumeDue};
};

}  // namespace svc
