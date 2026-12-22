// uses-cert: stamp-file GOLD 7BB0-C5D3-6D47-9284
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
// uses-cert: stamp GOLD 0DDF-6E62-DCE4-7951
struct SilentDsp {
    // uses-cert: stamp GOLD F013-0517-FE5F-17BD
    SilentDsp()
    {
        dsp::DspSnapshot status;
        status.state = dsp::DspState::Running;
        snapshot.publish(status);
    }

    /// Whether the profile was written.
    // uses-cert: stamp GOLD 1317-D428-C726-464C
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
// uses-cert: stamp GOLD B3D2-6428-2AD4-C9EC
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

/// Mute, unmute and route give up after the wait of a switch command.
// uses-cert: stamp GOLD 16A1-246B-8A85-BA99
TEST(SourceChangeWait, ASwitchCommandGivesUpAtItsLimit)
{
    SilentDsp dsp;
    const auto wait = values::kAgreedSwitchWait;
    expectGivesUp(dsp, wait, [&] { return dsp.mute.mute().has_value(); });
    expectGivesUp(dsp, wait, [&] { return dsp.mute.unmute().has_value(); });
    expectGivesUp(dsp, wait,
        [&] { return dsp.route.route(svc::AudioSource::Fm).has_value(); });
}

/// The profile gives up before the time its port allows.
// uses-cert: stamp GOLD 4A16-E954-CB09-508B
TEST(SourceChangeWait, TheProfileGivesUpInsideItsBound)
{
    SilentDsp dsp;
    const Elapsed took = timed([&] { EXPECT_FALSE(dsp.writeProfile()); });
    EXPECT_GE(took, values::kAgreedProfileWait);
    EXPECT_LT(took, values::kAgreedProfileBound);
    EXPECT_FALSE(dsp.mailbox.takeNext());
}

/// The volume gives up after its own, longer, wait.
// uses-cert: stamp GOLD 4025-497E-80E5-1069
TEST(SourceChangeWait, TheVolumeGivesUpAtItsLimit)
{
    SilentDsp dsp;
    expectGivesUp(dsp, values::kAgreedVolumeWait, [&] {
        return dsp.volume.setVolume(values::kAskedLevel).has_value();
    });
}

/// Every step timing out, one after the other, stays within the time the
/// services give a change of source.
// uses-cert: stamp GOLD 367E-9259-C7A8-0C74
TEST(SourceChangeWait, TheWholeChangeStaysWithinItsBudget)
{
    SilentDsp dsp;
    const Elapsed took = timed([&] {
        EXPECT_FALSE(dsp.mute.mute());
        EXPECT_FALSE(dsp.route.route(svc::AudioSource::Bluetooth));
        EXPECT_FALSE(dsp.writeProfile());
        EXPECT_FALSE(dsp.mute.unmute());
        EXPECT_FALSE(dsp.volume.setVolume(values::kAskedLevel));
    });
    EXPECT_LE(took, values::kSourceChangeBudget);
}
