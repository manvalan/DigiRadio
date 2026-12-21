// uses-cert: stamp-file GOLD D96E-0799-A6F1-5279
/// @file
/// Which source is really connected to the output.
#pragma once

#include <atomic>
#include <cstdint>
#include <expected>

#include "svc/audio_source.hpp"
#include "svc/source_ports.hpp"

namespace svc {

/// What is applied to the DSP.
enum class RouteState : std::uint8_t { Pending, Routed };

/// The one owner of the route port: it keeps the chosen source and whether
/// the DSP really has it.
// uses-cert: stamp GOLD 5FA3-6A50-1885-C60D
class RouteKeeper {
public:
    /// Nothing is routed yet. The route must outlive this.
    // uses-cert: stamp GOLD D1DA-23FE-744F-B13E
    RouteKeeper(ISourceRoute& route, AudioSource initial)
        : route_(route), current_(initial)
    {
    }

    /// The chosen source; safe to read from any task.
    // uses-cert: stamp GOLD E9BD-27AF-C69F-AC34
    [[nodiscard]] AudioSource current() const noexcept { return current_; }

    /// What the DSP has.
    // uses-cert: stamp GOLD F2BF-A51D-99AA-6785
    [[nodiscard]] RouteState state() const noexcept { return state_; }

    /// True when exactly this source is routed.
    [[nodiscard]] bool holds(AudioSource source) const noexcept;

    /// Forgets the route: the DSP was powered again.
    // uses-cert: stamp GOLD AA08-F579-317D-C371
    void expire() noexcept { state_ = RouteState::Pending; }

    /// Routes the target; when refused writes the current source again, as
    /// the DSP may have taken part of the change.
    [[nodiscard]] std::expected<void, SourceError> route(AudioSource target);

private:
    ISourceRoute& route_;
    std::atomic<AudioSource> current_;
    RouteState state_{RouteState::Pending};
};

}  // namespace svc
