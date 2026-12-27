// uses-cert: stamp-file GOLD 9B40-7394-6773-D767
/// @file
/// Host tests of the sound section of a device that cannot write it.

#include <gtest/gtest.h>

#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/factory_sound.hpp"
#include "dsp_ports_test_constants.hpp"

namespace {

using api::PortFailure;

/// The answer to the factory sound after the change.
template <typename Change>
// uses-cert: stamp GOLD A4D2-4498-82A7-6DC1
std::expected<void, PortFailure> appliedAfter(Change change)
{
    dsp_ports::FactorySound factory;
    dsp_ports::SoundView sound = *factory.current();
    change(sound);
    return factory.apply(sound, dsp_ports::kNoConfirmTimeout);
}

/// True when the changed sound is refused.
template <typename Change>
// uses-cert: stamp GOLD 256E-7BFD-589C-7B10
bool refused(Change change)
{
    const auto applied = appliedAfter(change);
    return !applied && applied.error() == PortFailure::Rejected;
}

}  // namespace

/// The flat equalizer of program v6 as downloaded, over the centres of the
/// profile.
// uses-cert: stamp GOLD 565D-F1E3-FA08-D59E
TEST(FactorySound, ShowsTheSoundOfTheProgram)
{
    using namespace dsp_ports::test;
    dsp_ports::FactorySound factory;
    const auto sound = factory.current();
    ASSERT_TRUE(sound);
    for (std::size_t band = 0; band < api::kEqBandCount; ++band) {
        const api::EqBandView& shown = sound->eq.at(band);
        const api::EqBandView& wanted = kShownBands[band];
        EXPECT_EQ(shown.gainDb, wanted.gainDb) << band;
        EXPECT_EQ(shown.centerHz, wanted.centerHz) << band;
        EXPECT_EQ(shown.q, wanted.q) << band;
        EXPECT_EQ(shown.locked, wanted.locked) << band;
    }
    EXPECT_EQ(sound->enhancements.stereoLevel, kShownLevel);
    EXPECT_EQ(sound->enhancements.bassLevel, kShownLevel);
}

/// What it shows it accepts.
// uses-cert: stamp GOLD 1FC0-5196-379A-8786
TEST(FactorySound, AcceptsItsOwnSound)
{
    EXPECT_TRUE(appliedAfter([](auto&) {}));
}

/// Any change of any band or level is refused.
// uses-cert: stamp GOLD ED8A-81E3-F61F-0326
TEST(FactorySound, RefusesAChangedSound)
{
    using namespace dsp_ports::test;
    for (std::size_t band = 0; band < api::kEqBandCount; ++band) {
        EXPECT_TRUE(refused(
            [band](auto& s) { s.eq.at(band).gainDb = kOtherGainDb; }));
        EXPECT_TRUE(refused(
            [band](auto& s) { s.eq.at(band).centerHz = kOtherCenterHz; }));
        EXPECT_TRUE(
            refused([band](auto& s) { s.eq.at(band).q = kOtherQ; }));
    }
    EXPECT_TRUE(refused(
        [](auto& s) { s.enhancements.stereoLevel = kSomeLevel; }));
    EXPECT_TRUE(
        refused([](auto& s) { s.enhancements.bassLevel = kSomeLevel; }));
}

/// The app never sends locked back, so it is not compared.
// uses-cert: stamp GOLD 0753-7F8F-35D6-294D
TEST(FactorySound, IgnoresTheLockedMark)
{
    EXPECT_TRUE(appliedAfter([](auto& s) { s.eq.front().locked = false; }));
}

/// A gain or Q off by 0.01, as a rounding of the app gives, is the same
/// sound; more is a change.
// uses-cert: stamp GOLD DFF7-E34E-82A1-AC7B
TEST(FactorySound, ToleratesOneHundredth)
{
    using namespace dsp_ports::test;
    for (std::size_t band = 0; band < api::kEqBandCount; ++band) {
        for (const double sign : {1.0, -1.0}) {
            EXPECT_TRUE(appliedAfter([band, sign](auto& s) {
                s.eq.at(band).gainDb += sign * kToleratedOffset;
                s.eq.at(band).q += sign * kToleratedOffset;
            })) << band;
        }
        EXPECT_TRUE(refused(
            [band](auto& s) { s.eq.at(band).gainDb += kRefusedOffset; }));
        EXPECT_TRUE(refused(
            [band](auto& s) { s.eq.at(band).q += kRefusedOffset; }));
    }
}
