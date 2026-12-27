// uses-cert: stamp-file GOLD F249-735F-96C6-70B2
/// @file
/// The states of the web radio and the only ways between them.
#pragma once

#include <cstdint>
#include <optional>

#include "stream/stream_names.hpp"

namespace stream {

/// What happens to the web radio; a failure and a refusal carry their
/// reason and have their own calls.
enum class StreamEvent : std::uint8_t {
    /// A command to play, or a new address.
    Start,
    /// A command to stop.
    Stop,
    /// The station answered with audio.
    Connected,
    /// The ring holds enough to sound.
    Prefilled,
    /// The ring ran empty while playing.
    Starved,
    /// The wait after a failure is over.
    RetryDue,
    /// The flash is taken by an update.
    FlashBusy,
    /// The flash is free again.
    FlashFree,
    /// The phone takes the output.
    PhoneStarted,
    /// The phone let go.
    PhoneEnded,
    /// The output can be claimed again.
    Available,
};

/// An event that the state does not allow leaves it as it is. After a firm
/// error only Start and Stop are heard.
// uses-cert: stamp GOLD AA6A-E6AE-4BE2-9EFA
class StreamStateMachine {
public:
    /// Moves on the event.
    void apply(StreamEvent event) noexcept;

    /// The attempt under way failed, for this reason.
    void fail(StreamError reason) noexcept;

    /// The output cannot be had: Esp32I2sOff, DspNotRunning or Held;
    /// any other reason is not a refusal and is ignored.
    void refuse(StreamError reason) noexcept;

    /// The state now.
    [[nodiscard]] StreamState state() const noexcept;

    /// The reason of Error and Unavailable; empty in the other states.
    [[nodiscard]] std::optional<StreamError> error() const noexcept;

private:
    void noteCommand(StreamEvent event) noexcept;
    [[nodiscard]] bool stoppedByFirmError() const noexcept;

    StreamState state_ = StreamState::Idle;
    std::optional<StreamError> error_;
    /// Whether the last command asked to play.
    bool wanted_ = false;
};

}  // namespace stream
