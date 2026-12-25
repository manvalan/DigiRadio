// uses-cert: stamp-file GOLD 0861-D813-7E91-E982
/// @file
/// Worst case of a change of source: host tests of how long each adapter
/// waits for a DSP task that never answers.

#include <gtest/gtest.h>

#include <chrono>

#include "dsp_ports/mute_adapter.hpp"
#include "dsp_ports/sound_profile_sink_adapter.hpp"
#include "dsp_ports/source_route_adapter.hpp"
#include "dsp_ports/volume_adapter.hpp"
#include "dsp_ports_test_constants.hpp"
#include "timed.hpp"

namespace {

namespace values = dsp_ports::test;
using Elapsed = std::chrono::steady_clock::duration;
using dsp_ports::test::timed;

/// A mailbox nobody serves, under a DSP published as running, and the four
/// adapters of a change of source.
// uses-cert: stamp GOLD 0356-2AB2-2172-8A62
struct SilentDsp {
    // uses-cert: stamp GOLD FCC2-1C5A-F079-D790
    SilentDsp()
    {
        dsp::DspSnapshot status;
        status.state = dsp::DspState::Running;
        snapshot.publish(status);
    }

    /// Whether the profile was written.
    // uses-cert: stamp GOLD 91B4-AE56-DDB8-42EA
    bool writeProfile()
    {
        const auto written = profile.apply(
            svc::ProfiledSource::Bluetooth, core::SoundProfile::factory());
        return written.has_value();
    }

    dsp::AudioMailbox mailbox;
    dsp::AudioSnapshot snapshot;
    dsp_ports::MuteAdapter mute{mailbox};
    dsp_ports::SourceRouteAdapter route{mailbox};
    dsp_ports::SoundProfileSinkAdapter profile{mailbox, snapshot};
    dsp_ports::VolumeAdapter volume{mailbox};
};

/// The call fails after its whole wait, not much later, and leaves no
/// command behind.
template <typename Call>
// uses-cert: stamp GOLD 31FF-2D3C-3056-1561
void expectGivesUp(
    SilentDsp& dsp, std::chrono::milliseconds wait, Call succeeds)
{
    bool done = true;
    const Elapsed took = timed([&] { done = succeeds(); });
    EXPECT_FALSE(done);
    EXPECT_GE(took, wait);
    EXPECT_LT(took, wait + values::kWakeSlack);
    EXPECT_FALSE(dsp.mailbox.takeNext());
}

}  // namespace

/// Mute and unmute give up after the wait of a switch command.
// uses-cert: stamp GOLD 68CB-36E1-49BB-99F4
TEST(SourceChangeWait, ASwitchCommandGivesUpAtItsLimit)
{
    SilentDsp dsp;
    const auto wait = values::kAgreedSwitchWait;
    expectGivesUp(dsp, wait, [&] { return dsp.mute.mute().has_value(); });
    expectGivesUp(dsp, wait, [&] { return dsp.mute.unmute().has_value(); });
}

/// The route, which crosses the inputs, has a longer wait of its own.
// uses-cert: stamp GOLD 3A37-7B4A-3B01-052C
TEST(SourceChangeWait, TheRouteGivesUpAtItsLimit)
{
    SilentDsp dsp;
    expectGivesUp(dsp, values::kAgreedRouteWait,
        [&] { return dsp.route.route(svc::AudioSource::Fm).has_value(); });
}

/// The profile gives up before the time its port allows.
// uses-cert: stamp GOLD 5E09-CE9E-BDA1-10C0
TEST(SourceChangeWait, TheProfileGivesUpInsideItsBound)
{
    SilentDsp dsp;
    const Elapsed took = timed([&] { EXPECT_FALSE(dsp.writeProfile()); });
    EXPECT_GE(took, values::kAgreedProfileWait);
    EXPECT_LT(took, values::kAgreedProfileBound);
    EXPECT_FALSE(dsp.mailbox.takeNext());
}

/// The volume gives up after its own, longer, wait.
// uses-cert: stamp GOLD 8800-5481-2CCF-31E7
TEST(SourceChangeWait, TheVolumeGivesUpAtItsLimit)
{
    SilentDsp dsp;
    expectGivesUp(dsp, values::kAgreedVolumeWait, [&] {
        return dsp.volume.setVolume(values::kAskedLevel).has_value();
    });
}

/// Every step of a change on v6 timing out, one after the other, stays within
/// the time the services give a change of source: nothing is muted first.
// uses-cert: stamp GOLD 7FEF-8E94-A3F0-ACFB
TEST(SourceChangeWait, TheWholeChangeStaysWithinItsBudget)
{
    SilentDsp dsp;
    const Elapsed took = timed([&] {
        EXPECT_FALSE(dsp.route.route(svc::AudioSource::Bluetooth));
        EXPECT_FALSE(dsp.writeProfile());
        EXPECT_FALSE(dsp.mute.unmute());
        EXPECT_FALSE(dsp.volume.setVolume(values::kAskedLevel));
    });
    EXPECT_LE(took, values::kSourceChangeBudget);
}
