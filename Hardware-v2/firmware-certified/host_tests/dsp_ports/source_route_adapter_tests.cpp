// uses-cert: stamp-file GOLD 84F9-66A5-C3B8-36E5
/// @file
/// Host tests of the source route over the DSP task.

#include <gtest/gtest.h>

#include <variant>

#include "dsp_ports/source_route_adapter.hpp"
#include "scripted_dsp.hpp"

namespace {

using dsp_ports::test::ScriptedDsp;
using Source = svc::AudioSource;

/// Routes a source and expects exactly one selector command for the input.
// uses-cert: stamp GOLD 270B-6B68-8E93-1114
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
// uses-cert: stamp GOLD 20A4-BC9B-745B-990C
svc::SourceError errorFor(dsp::DspError cause)
{
    dsp::AudioMailbox mailbox;
    ScriptedDsp chip{mailbox, std::unexpected(cause)};
    dsp_ports::SourceRouteAdapter route{mailbox};
    return route.route(Source::Fm).error();
}

}  // namespace

/// Each source goes to its input of the selector; both tuners to the radio.
// uses-cert: stamp GOLD 52C3-C751-CA28-D781
TEST(SourceRouteAdapter, SelectsTheInputOfTheSource)
{
    expectInput(Source::Fm, dsp::SourceIndex::Radio);
    expectInput(Source::Dab, dsp::SourceIndex::Radio);
    expectInput(Source::Bluetooth, dsp::SourceIndex::Bluetooth);
    expectInput(Source::Esp32, dsp::SourceIndex::Esp32);
    expectInput(Source::Beep, dsp::SourceIndex::Beep);
}

/// Only a missing supply is told apart from the other failures.
// uses-cert: stamp GOLD 8B12-513E-8D78-9EDF
TEST(SourceRouteAdapter, MapsTheFailures)
{
    EXPECT_EQ(errorFor(dsp::DspError::NotPowered),
              svc::SourceError::AnalogOff);
    EXPECT_EQ(errorFor(dsp::DspError::Spi), svc::SourceError::RouteFailed);
    EXPECT_EQ(errorFor(dsp::DspError::Unhealthy),
              svc::SourceError::RouteFailed);
}

/// With no DSP task the route fails within the wait and leaves no command.
// uses-cert: stamp GOLD AF2D-D12E-5672-5EEC
TEST(SourceRouteAdapter, WithoutAnAnswerFails)
{
    dsp::AudioMailbox mailbox;
    dsp_ports::SourceRouteAdapter route{mailbox};
    EXPECT_EQ(route.route(Source::Fm).error(),
              svc::SourceError::RouteFailed);
    EXPECT_FALSE(mailbox.takeNext());
}
