// uses-cert: stamp-file GOLD 70A4-340D-02EC-5904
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
#include "main_glue/stopped_radio.hpp"

namespace {

/// The stopped radio whose DSP task then takes the bands, is silent past
/// their first wait and publishes them as in force.
// uses-cert: stamp GOLD C968-E7E7-8D7C-9E4C
struct LateBands : app_test::StoppedRadio {
    /// PUT of that profile through the port of the routes.
    // uses-cert: stamp GOLD F598-3CC6-798B-C8D0
    std::expected<void, api::PortFailure> put(api::AudioSource source)
    {
        const auto profile = asking(source);
        dsp_ports::test::ScriptedDsp task{
            radio.chip.bench.mailbox, dsp_ports::test::Outcome(),
            std::chrono::milliseconds::zero(),
            [this, profile, first = true]() mutable {
                if (std::exchange(first, false)) {
                    std::this_thread::sleep_for(
                        dsp_ports::test::kPastCurveWait);
                    comeIntoForce(profile);
                }
            }};
        return radio.ports.audio.apply(profile);
    }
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
