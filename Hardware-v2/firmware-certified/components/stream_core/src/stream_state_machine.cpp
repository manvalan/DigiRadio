// uses-cert: stamp-file GOLD BE18-4B4D-BE3F-623D
/// @file
/// The moves of the web radio as a table.

#include "stream/stream_state_machine.hpp"

#include <algorithm>
#include <array>

#include "stream/reconnect_schedule.hpp"

namespace stream {

namespace {

/// One move allowed.
// uses-cert: stamp GOLD 9296-8CA6-13CA-57E5
struct Move {
    StreamState from;
    StreamEvent event;
    StreamState to;
};

using State = StreamState;
using Event = StreamEvent;

/// Every move allowed.
constexpr auto kMoves = std::to_array<Move>({
    {State::Idle, Event::Start, State::Connecting},
    {State::Connecting, Event::Start, State::Connecting},
    {State::Buffering, Event::Start, State::Connecting},
    {State::Playing, Event::Start, State::Connecting},
    {State::Error, Event::Start, State::Connecting},
    {State::Connecting, Event::Stop, State::Idle},
    {State::Buffering, Event::Stop, State::Idle},
    {State::Playing, Event::Stop, State::Idle},
    {State::Error, Event::Stop, State::Idle},
    {State::PausedUpdate, Event::Stop, State::Idle},
    {State::Yielded, Event::Stop, State::Idle},
    {State::Connecting, Event::Connected, State::Buffering},
    {State::Buffering, Event::Prefilled, State::Playing},
    {State::Playing, Event::Starved, State::Buffering},
    {State::Error, Event::RetryDue, State::Connecting},
    {State::Connecting, Event::FlashBusy, State::PausedUpdate},
    {State::Buffering, Event::FlashBusy, State::PausedUpdate},
    {State::Playing, Event::FlashBusy, State::PausedUpdate},
    {State::Error, Event::FlashBusy, State::PausedUpdate},
    {State::Yielded, Event::FlashBusy, State::PausedUpdate},
    {State::PausedUpdate, Event::FlashFree, State::Connecting},
    {State::Connecting, Event::PhoneStarted, State::Yielded},
    {State::Buffering, Event::PhoneStarted, State::Yielded},
    {State::Playing, Event::PhoneStarted, State::Yielded},
    {State::Error, Event::PhoneStarted, State::Yielded},
    {State::Yielded, Event::PhoneEnded, State::Connecting},
    {State::Unavailable, Event::Available, State::Connecting},
});

// uses-cert: stamp GOLD FAFC-ED7D-7CCF-F2C3
bool isCommand(StreamEvent event) noexcept
{
    return event == Event::Start || event == Event::Stop;
}

// uses-cert: stamp GOLD 6FE7-E534-5510-02A4
bool isRefusal(StreamError reason) noexcept
{
    return reason == StreamError::Esp32I2sOff ||
           reason == StreamError::DspNotRunning ||
           reason == StreamError::Held;
}

// uses-cert: stamp GOLD 965D-B295-FE60-4544
bool isUnderWay(StreamState state) noexcept
{
    return state == State::Connecting || state == State::Buffering ||
           state == State::Playing;
}

/// Where the event leads from the state; empty when it is not allowed.
// uses-cert: stamp GOLD 49A6-1A0C-1D3F-A071
std::optional<StreamState> nextState(StreamState from,
                                     StreamEvent event) noexcept
{
    const auto move = std::ranges::find_if(kMoves, [&](const Move& row) {
        return row.from == from && row.event == event;
    });
    if (move == kMoves.end()) {
        return std::nullopt;
    }
    return move->to;
}

}  // namespace

// uses-cert: stamp GOLD 99C4-2FF6-82B3-48C9
void StreamStateMachine::apply(StreamEvent event) noexcept
{
    if (stoppedByFirmError() && !isCommand(event)) {
        return;
    }
    noteCommand(event);
    const auto next = nextState(state_, event);
    if (!next) {
        return;
    }
    // Nothing connects that no command asked for.
    state_ = *next == State::Connecting && !wanted_ ? State::Idle : *next;
    error_.reset();
}

/// A Stop is remembered in any state; a Start only where it is allowed.
// uses-cert: stamp GOLD D471-470D-0976-DB30
void StreamStateMachine::noteCommand(StreamEvent event) noexcept
{
    if (event == Event::Stop) {
        wanted_ = false;
    } else if (event == Event::Start && nextState(state_, event)) {
        wanted_ = true;
    }
}

// uses-cert: stamp GOLD 7806-D196-0568-B930
void StreamStateMachine::fail(StreamError reason) noexcept
{
    const bool retrying = state_ == State::Error && !stoppedByFirmError();
    if (!isUnderWay(state_) && !retrying) {
        return;
    }
    state_ = State::Error;
    error_ = reason;
    wanted_ = wanted_ && !isFirm(reason);
}

// uses-cert: stamp GOLD 078F-ECA2-D57E-D2B6
void StreamStateMachine::refuse(StreamError reason) noexcept
{
    if (isRefusal(reason)) {
        state_ = State::Unavailable;
        error_ = reason;
    }
}

// uses-cert: stamp GOLD 03F6-A322-861B-131C
StreamState StreamStateMachine::state() const noexcept { return state_; }

// uses-cert: stamp GOLD 9F63-1B8C-C42F-CF0F
std::optional<StreamError> StreamStateMachine::error() const noexcept
{
    return error_;
}

// uses-cert: stamp GOLD 1A96-F135-BEAC-F77F
bool StreamStateMachine::stoppedByFirmError() const noexcept
{
    return state_ == State::Error && isFirm(*error_);
}

}  // namespace stream
