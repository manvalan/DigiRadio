// uses-cert: stamp-file GOLD 6FA9-5A4C-1306-D367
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
// uses-cert: stamp GOLD 37BD-1B10-7806-3245
struct RoutedBench {
    /// Publishes a running chip on this selector input.
    // uses-cert: stamp GOLD 26B7-3D56-D3D6-FB5D
    void publish(SourceIndex input)
    {
        snapshot.publish({DspState::Running, std::nullopt,
            dsp::AudioSettings{dsp_ports::test::kOtherDb, false, input}});
    }

    /// Publishes a state whose audio is not known for this reason.
    // uses-cert: stamp GOLD D65A-2EA4-C7DE-FA80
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
// uses-cert: stamp GOLD 0B1E-B915-042D-8501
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
// uses-cert: stamp GOLD 7F46-F52A-98FA-D581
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
// uses-cert: stamp GOLD B2B9-0521-44F1-031B
TEST(RoutedSourceAdapter, NamesTheInputOfTheChip)
{
    RoutedBench bench;
    for (const Routed& routed : kRouted) {
        bench.publish(routed.index);
        EXPECT_EQ(bench.adapter.routedInput(), routed.input);
    }
}

/// Without a reading there is no input: a missing supply is told apart.
// uses-cert: stamp GOLD D8B4-2362-9AA2-3E2F
TEST(RoutedSourceAdapter, TellsWhyTheInputIsNotKnown)
{
    RoutedBench bench;
    EXPECT_EQ(bench.adapter.routedInput().error(), SourceError::AnalogOff);
    for (const Unknown& unknown : kUnknown) {
        bench.publish(unknown.state, unknown.why);
        EXPECT_EQ(bench.adapter.routedInput().error(), unknown.told);
    }
}

/// With every input closed there is no input to name.
// uses-cert: stamp GOLD B2F3-C913-6A9B-F2B3
TEST(RoutedSourceAdapter, NamesNoInputWithEveryInputClosed)
{
    RoutedBench bench;
    bench.snapshot.publish({DspState::Running, std::nullopt,
        dsp::AudioSettings{dsp_ports::test::kOtherDb, false, std::nullopt}});
    EXPECT_EQ(bench.adapter.routedInput().error(), SourceError::RouteFailed);
}

/// Asking neither uses the bus nor commands the DSP task.
// uses-cert: stamp GOLD C29E-D2F5-E673-F81C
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
// uses-cert: stamp GOLD A6B0-92D8-7DFC-C60D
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
