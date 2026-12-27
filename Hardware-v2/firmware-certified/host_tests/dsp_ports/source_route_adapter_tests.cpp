// uses-cert: stamp-file GOLD ED67-0753-F5E0-7CC9
/// @file
/// Host tests of the source route over the DSP task.

#include <gtest/gtest.h>

#include <variant>

#include "dsp_error_outcomes.hpp"
#include "dsp_ports/source_route_adapter.hpp"
#include "scripted_dsp.hpp"

namespace {

using dsp_ports::test::ScriptedDsp;
using Source = svc::AudioSource;

/// Routes a source and expects exactly one selector command for the input.
// uses-cert: stamp GOLD A137-0739-C73D-AC45
void expectInput(Source source, dsp::SourceIndex input)
{
    dsp::AudioMailbox mailbox;
    ScriptedDsp chip{mailbox};
    dsp_ports::SourceRouteAdapter route{mailbox};
    EXPECT_TRUE(route.route(source));
    const auto seen = chip.commands();
    ASSERT_EQ(seen.size(), 1);
    EXPECT_EQ(std::get<dsp::SetSourceIndex>(seen.front()).source, input);
}

/// The error of a route that the DSP task answers with this cause.
// uses-cert: stamp GOLD 5422-1C9D-D786-1B3B
svc::SourceError errorFor(dsp::DspError cause)
{
    dsp::AudioMailbox mailbox;
    ScriptedDsp chip{mailbox, std::unexpected(cause)};
    dsp_ports::SourceRouteAdapter route{mailbox};
    return route.route(Source::Fm).error();
}

}  // namespace

/// Each source goes to its input of the selector; both tuners to the radio.
// uses-cert: stamp GOLD 3470-9055-2B2C-DFD7
TEST(SourceRouteAdapter, SelectsTheInputOfTheSource)
{
    expectInput(Source::Fm, dsp::SourceIndex::Radio);
    expectInput(Source::Dab, dsp::SourceIndex::Radio);
    expectInput(Source::Bluetooth, dsp::SourceIndex::Bluetooth);
    expectInput(Source::Esp32, dsp::SourceIndex::Esp32);
    expectInput(Source::Beep, dsp::SourceIndex::Beep);
}

/// Only a missing supply is told apart from the other failures.
// uses-cert: stamp GOLD E8D0-AB29-CF81-4549
TEST(SourceRouteAdapter, MapsTheFailures)
{
    EXPECT_EQ(errorFor(dsp::DspError::NotPowered),
              svc::SourceError::AnalogOff);
    EXPECT_EQ(errorFor(dsp::DspError::Spi), svc::SourceError::RouteFailed);
    EXPECT_EQ(errorFor(dsp::DspError::Unhealthy),
              svc::SourceError::RouteFailed);
}

/// A held sound keeps its reason.
// uses-cert: stamp GOLD 52D5-4DEF-4F62-1F8F
TEST(SourceRouteAdapter, TellsAHeldSoundWithItsReason)
{
    using dsp::DspError;
    using svc::SourceError;
    EXPECT_EQ(errorFor(DspError::HeldStopping), SourceError::HeldStopping);
    EXPECT_EQ(errorFor(DspError::HeldSleepFade), SourceError::HeldSleepFade);
    EXPECT_EQ(errorFor(DspError::HeldDspDownload),
              SourceError::HeldDspDownload);
    EXPECT_EQ(errorFor(DspError::HeldOta), SourceError::HeldOta);
    EXPECT_EQ(errorFor(DspError::HeldRestart), SourceError::HeldRestart);
}

/// With no DSP task the route fails within the wait and leaves no command.
// uses-cert: stamp GOLD F7C1-5D3A-C303-AAAD
TEST(SourceRouteAdapter, WithoutAnAnswerFails)
{
    dsp::AudioMailbox mailbox;
    dsp_ports::SourceRouteAdapter route{mailbox};
    EXPECT_EQ(route.route(Source::Fm).error(),
              svc::SourceError::RouteFailed);
    EXPECT_FALSE(mailbox.takeNext());
}

/// Every cause of the DSP task has its fixed answer.
// uses-cert: stamp GOLD 0C19-1CF2-E3C4-37DF
TEST(SourceRouteAdapter, AnswersEveryCauseOfTheDspTask)
{
    std::size_t at = 0;
    for (const auto& row : dsp_ports::test::outcomes::kCauses) {
        EXPECT_EQ(std::to_underlying(row.cause), at++);
        EXPECT_EQ(errorFor(row.cause), row.route) << "cause " << at;
    }
}
