// uses-cert: stamp-file GOLD E2F8-6725-C20D-3356
/// @file
/// Host tests of the routed source read from the published status. Also run
/// under ThreadSanitizer.

#include <gtest/gtest.h>

#include <array>
#include <thread>

#include "dsp_ports/routed_source_adapter.hpp"
#include "dsp_ports_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::DspError;
using dsp::DspState;
using dsp::SourceIndex;
using dsp_ports::RoutedInput;
using svc::SourceError;

/// An adapter over a status the test publishes.
// uses-cert: stamp GOLD D971-DCDB-A2ED-9C8F
struct RoutedBench {
    /// Publishes a running chip on this selector input.
    // uses-cert: stamp GOLD 409E-E53E-678F-044F
    void publish(SourceIndex input)
    {
        snapshot.publish({DspState::Running, std::nullopt,
            dsp::AudioSettings{dsp_ports::test::kOtherDb, false, input}});
    }

    /// Publishes a state whose audio is not known for this reason.
    // uses-cert: stamp GOLD 0A68-5E8E-FB28-42C7
    void publish(DspState state, DspError why)
    {
        snapshot.publish({state, std::nullopt, std::unexpected(why)});
    }

    /// Status the adapter reads.
    dsp::AudioSnapshot snapshot;
    /// The adapter under test.
    dsp_ports::RoutedSourceAdapter adapter{snapshot};
};

/// A selector index and the input it is for the services.
// uses-cert: stamp GOLD 87AF-16A5-FDB0-925B
struct Routed {
    SourceIndex index;
    RoutedInput input;
};

constexpr auto kRouted = std::to_array<Routed>({
    {SourceIndex::Radio, RoutedInput::Tuner},
    {SourceIndex::Bluetooth, RoutedInput::Bluetooth},
    {SourceIndex::Beep, RoutedInput::Beep},
    {SourceIndex::Esp32, RoutedInput::Esp32},
});

/// A state without audio, its cause and what the services are told.
// uses-cert: stamp GOLD 3200-5D39-A2C0-5B47
struct Unknown {
    DspState state;
    DspError why;
    SourceError told;
};

constexpr auto kUnknown = std::to_array<Unknown>({
    {DspState::AnalogOff, DspError::NotPowered, SourceError::AnalogOff},
    {DspState::Booting, DspError::CoreNotRunning, SourceError::RouteFailed},
    {DspState::Failed, DspError::CoreNotRunning, SourceError::RouteFailed},
    {DspState::Running, DspError::Spi, SourceError::RouteFailed},
    {DspState::Running, DspError::Unhealthy, SourceError::RouteFailed},
});

}  // namespace

/// Each selector index names one input; FM and DAB share the tuner.
// uses-cert: stamp GOLD C6B9-5BB3-C7D2-88B2
TEST(RoutedSourceAdapter, NamesTheInputOfTheChip)
{
    RoutedBench bench;
    for (const Routed& routed : kRouted) {
        bench.publish(routed.index);
        EXPECT_EQ(bench.adapter.routedInput(), routed.input);
    }
}

/// Without a reading there is no input: a missing supply is told apart.
// uses-cert: stamp GOLD 4301-F0E1-D012-EB88
TEST(RoutedSourceAdapter, TellsWhyTheInputIsNotKnown)
{
    RoutedBench bench;
    EXPECT_EQ(bench.adapter.routedInput().error(), SourceError::AnalogOff);
    for (const Unknown& unknown : kUnknown) {
        bench.publish(unknown.state, unknown.why);
        EXPECT_EQ(bench.adapter.routedInput().error(), unknown.told);
    }
}

/// Asking neither uses the bus nor commands the DSP task.
// uses-cert: stamp GOLD 71C9-BB5D-39CC-F748
TEST(RoutedSourceAdapter, NeverTouchesTheBusOrTheMailbox)
{
    dsp::test::TaskBench bench;
    bench.task.tick();
    const dsp_ports::RoutedSourceAdapter adapter{bench.snapshot};
    const auto calls = bench.board.log.size();
    EXPECT_EQ(adapter.routedInput(), RoutedInput::Tuner);
    EXPECT_EQ(bench.board.log.size(), calls);
    EXPECT_FALSE(bench.mailbox.takeNext());
}

/// Asked while the status is published, it always gives an input.
// uses-cert: stamp GOLD 77A2-2724-F9F9-189F
TEST(RoutedSourceAdapter, IsSafeWhileTheStatusChanges)
{
    RoutedBench bench;
    bench.publish(SourceIndex::Radio);
    std::jthread task{[&bench] {
        for (const Routed& routed : kRouted) {
            bench.publish(routed.index);
        }
    }};
    for (std::size_t asked = 0; asked < kRouted.size(); ++asked) {
        EXPECT_TRUE(bench.adapter.routedInput());
    }
}
