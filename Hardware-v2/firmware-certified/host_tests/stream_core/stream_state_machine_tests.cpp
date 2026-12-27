// uses-cert: stamp-file GOLD F636-C566-0E1A-759F
/// @file
/// Every pair of state and event, and where failures and refusals lead.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>

#include "stream/stream_state_machine.hpp"

namespace {

using stream::StreamError;
using stream::StreamEvent;
using stream::StreamState;
using stream::StreamStateMachine;
using State = StreamState;
using Event = StreamEvent;

constexpr auto kStates = std::to_array(
    {State::Idle, State::Connecting, State::Buffering, State::Playing,
     State::Error, State::PausedUpdate, State::Yielded,
     State::Unavailable});

constexpr auto kEvents = std::to_array(
    {Event::Start, Event::Stop, Event::Connected, Event::Prefilled,
     Event::Starved, Event::RetryDue, Event::FlashBusy, Event::FlashFree,
     Event::PhoneStarted, Event::PhoneEnded, Event::Available});

// uses-cert: stamp GOLD 6E49-4E8E-FAD6-4991
struct Move {
    State from;
    Event event;
    State to;
};

/// Every move allowed; any other pair stays where it is.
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
    // Reached by a refusal before any command: nothing was asked.
    {State::Unavailable, Event::Available, State::Idle},
});

/// The last event of the road to a state that events alone reach.
constexpr auto kRoads = std::to_array<Move>({
    {State::Idle, Event::Start, State::Connecting},
    {State::Connecting, Event::Connected, State::Buffering},
    {State::Buffering, Event::Prefilled, State::Playing},
    {State::Connecting, Event::FlashBusy, State::PausedUpdate},
    {State::Connecting, Event::PhoneStarted, State::Yielded},
});

/// A machine brought to the state by the shortest road.
// uses-cert: stamp GOLD 296B-46D5-D924-298A
StreamStateMachine machineIn(State state)
{
    if (state == State::Error) {
        StreamStateMachine failed = machineIn(State::Connecting);
        failed.fail(StreamError::ConnectFailed);
        return failed;
    }
    StreamStateMachine machine;
    if (state == State::Unavailable) {
        machine.refuse(StreamError::Held);
    }
    const auto road = std::ranges::find(kRoads, state, &Move::to);
    if (road != kRoads.end()) {
        machine = machineIn(road->from);
        machine.apply(road->event);
    }
    return machine;
}

// uses-cert: stamp GOLD BDE1-E300-3DD4-E523
State expectedAfter(State from, Event event)
{
    const auto move = std::ranges::find_if(kMoves, [&](const Move& row) {
        return row.from == from && row.event == event;
    });
    return move == kMoves.end() ? from : move->to;
}

// uses-cert: stamp GOLD B009-133F-CC59-1C39
void expectEveryEvent(State from)
{
    for (const Event event : kEvents) {
        StreamStateMachine machine = machineIn(from);
        ASSERT_EQ(machine.state(), from);
        machine.apply(event);
        EXPECT_EQ(machine.state(), expectedAfter(from, event))
            << stream::nameOf(from) << ' ' << static_cast<int>(event);
    }
}

// uses-cert: stamp GOLD EC46-D85D-7CF5-6E83
TEST(StreamStateMachine, MovesOnlyAsAllowed)
{
    for (const State from : kStates) {
        expectEveryEvent(from);
    }
}

// uses-cert: stamp GOLD 5252-FCFD-6430-251F
TEST(StreamStateMachine, AFailureCarriesItsReasonUntilItIsLeft)
{
    StreamStateMachine machine = machineIn(State::Error);
    EXPECT_EQ(machine.error(), StreamError::ConnectFailed);
    machine.fail(StreamError::HttpStatus);
    EXPECT_EQ(machine.error(), StreamError::HttpStatus);
    machine.apply(Event::RetryDue);
    EXPECT_FALSE(machine.error().has_value());
}

// uses-cert: stamp GOLD 45DE-F01E-264C-8199
State failedFrom(State from)
{
    StreamStateMachine machine = machineIn(from);
    machine.fail(StreamError::DecoderFailed);
    return machine.state();
}

// uses-cert: stamp GOLD 7767-EAFD-43F9-5771
TEST(StreamStateMachine, OnlyAnAttemptUnderWayCanFail)
{
    for (const State from :
         {State::Connecting, State::Buffering, State::Playing}) {
        EXPECT_EQ(failedFrom(from), State::Error);
    }
    for (const State from : {State::Idle, State::PausedUpdate,
                             State::Yielded, State::Unavailable}) {
        EXPECT_EQ(failedFrom(from), from);
    }
}

// uses-cert: stamp GOLD 9ED0-76E2-5028-E4F1
TEST(StreamStateMachine, AfterAFirmErrorOnlyACommandMovesIt)
{
    for (const Event event :
         {Event::RetryDue, Event::FlashBusy, Event::PhoneStarted}) {
        StreamStateMachine machine = machineIn(State::Connecting);
        machine.fail(StreamError::PlaylistLoop);
        machine.apply(event);
        machine.fail(StreamError::ConnectFailed);
        EXPECT_EQ(machine.error(), StreamError::PlaylistLoop);
        machine.apply(Event::Start);
        EXPECT_EQ(machine.state(), State::Connecting);
    }
}

// uses-cert: stamp GOLD 1192-4A4B-5BEA-C0FE
TEST(StreamStateMachine, ARefusalIsUnavailableFromAnyState)
{
    for (const State from : kStates) {
        StreamStateMachine machine = machineIn(from);
        machine.refuse(StreamError::DspNotRunning);
        EXPECT_EQ(machine.state(), State::Unavailable);
        EXPECT_EQ(machine.error(), StreamError::DspNotRunning);
    }
}

// uses-cert: stamp GOLD 8AC4-4FCE-994A-45AF
TEST(StreamStateMachine, AnotherErrorIsNoRefusal)
{
    StreamStateMachine machine = machineIn(State::Playing);
    machine.refuse(StreamError::ConnectFailed);
    EXPECT_EQ(machine.state(), State::Playing);
    machine.refuse(StreamError::Esp32I2sOff);
    EXPECT_EQ(machine.state(), State::Unavailable);
    machine.refuse(StreamError::Held);
    EXPECT_EQ(machine.error(), StreamError::Held);
}

/// Where the output coming back leads a radio refused while playing.
// uses-cert: stamp GOLD A09D-C54F-4C1A-8B4F
State availableAfter(Event meanwhile)
{
    StreamStateMachine machine = machineIn(State::Playing);
    machine.refuse(StreamError::Held);
    machine.apply(meanwhile);
    machine.apply(Event::Available);
    return machine.state();
}

// uses-cert: stamp GOLD 4FC5-1B42-3571-FE3F
TEST(StreamStateMachine, ComesBackWhenAvailableOnlyIfStillWanted)
{
    EXPECT_EQ(availableAfter(Event::FlashFree), State::Connecting);
    EXPECT_EQ(availableAfter(Event::Stop), State::Idle);
}

// uses-cert: stamp GOLD 9A95-32D0-85CD-5C5A
TEST(StreamStateMachine, AStartRefusedIsNotRemembered)
{
    StreamStateMachine machine = machineIn(State::Unavailable);
    machine.apply(Event::Start);
    machine.apply(Event::Available);
    EXPECT_EQ(machine.state(), State::Idle);
}

// uses-cert: stamp GOLD 6A44-B8DD-E0CF-5E81
TEST(StreamStateMachine, AFirmErrorIsNotWantedBack)
{
    StreamStateMachine machine = machineIn(State::Connecting);
    machine.fail(StreamError::OutOfMemory);
    machine.refuse(StreamError::Held);
    machine.apply(Event::Available);
    EXPECT_EQ(machine.state(), State::Idle);
}

}  // namespace
