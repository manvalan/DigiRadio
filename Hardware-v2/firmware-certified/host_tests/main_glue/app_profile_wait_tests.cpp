// uses-cert: stamp-file GOLD DD68-961B-D113-6442
/// @file
/// Late curve bands of a profile on the composition of main/: they are
/// looked for again only when the request keeps the source.

#include <gtest/gtest.h>

#include <chrono>
#include <expected>
#include <thread>
#include <utility>

#include "dsp_ports/dsp_ports_test_constants.hpp"
#include "dsp_ports/scripted_dsp.hpp"
#include "main_glue/app_contract_rig.hpp"

namespace {

using app_test::AppRadio;
using glue_test::Board;

/// The radio past its start, whose DSP task then takes the bands, is silent
/// past their first wait and publishes them as in force.
// uses-cert: stamp GOLD 8A0E-4AB8-6307-02C3
struct LateBands {
    // uses-cert: stamp GOLD BBE9-49C6-D950-F567
    LateBands()
    {
        radio.run(glue_test::kManyRounds);
        radio.chip.thread.request_stop();
        radio.chip.thread.join();
    }

    /// The profile shown with one band changed, ending on this source.
    // uses-cert: stamp GOLD 7CBD-917E-8B46-632B
    api::AudioProfileView asking(api::AudioSource source)
    {
        api::AudioProfileView profile = radio.ports.audio.profile().value();
        profile.eq.at(dsp_ports::test::kChangedBand).gainDb =
            dsp_ports::test::kOtherGainDb;
        profile.source = source;
        return profile;
    }

    /// Publishes, after the silence, the band of the profile as the chip's.
    // uses-cert: stamp GOLD 0A34-A76B-51D6-1124
    void comeIntoForce(const api::AudioProfileView& profile)
    {
        std::this_thread::sleep_for(dsp_ports::test::kPastCurveWait);
        const auto& band = profile.eq.at(dsp_ports::test::kChangedBand);
        dsp::DspSnapshot status = radio.chip.bench.snapshot.latest();
        status.sound.eq.at(dsp_ports::test::kChangedBand) =
            *dsp::EqBandSetting::make(band.centerHz, band.q, band.gainDb);
        radio.chip.bench.snapshot.publish(status);
    }

    /// PUT of that profile through the port of the routes.
    // uses-cert: stamp GOLD E566-768C-1869-E328
    std::expected<void, api::PortFailure> put(api::AudioSource source)
    {
        const auto profile = asking(source);
        dsp_ports::test::ScriptedDsp task{
            radio.chip.bench.mailbox, dsp_ports::test::Outcome(),
            std::chrono::milliseconds::zero(),
            [this, profile, first = true]() mutable {
                if (std::exchange(first, false)) {
                    comeIntoForce(profile);
                }
            }};
        return radio.ports.audio.apply(profile);
    }

    Board board;
    AppRadio radio{board};
};

}  // namespace

/// With the source kept, bands found in force are a success.
// uses-cert: stamp GOLD 880F-CC40-AF3C-B571
TEST(AppProfileWait, LateBandsInForceAreConfirmedWithTheSourceKept)
{
    LateBands late;
    EXPECT_TRUE(late.put(api::AudioSource::Radio));
}

/// The selector still has to change the source: no second wait, so the late
/// command stays a Timeout and nothing is routed.
// uses-cert: stamp GOLD ECC9-211A-BB28-341F
TEST(AppProfileWait, LateBandsAreNotLookedForWhenTheSourceChanges)
{
    LateBands late;
    EXPECT_EQ(late.put(api::AudioSource::Beep),
              std::unexpected(api::PortFailure::Timeout));
    EXPECT_EQ(late.radio.ports.audio.profile().value().source,
              api::AudioSource::Radio);
}
