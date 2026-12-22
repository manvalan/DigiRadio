// uses-cert: stamp-file GOLD FECA-A69A-19C4-F17B
/// @file
/// Host tests of the sound section of a device that cannot write it.

#include <gtest/gtest.h>

#include "dsp_ports/factory_sound.hpp"
#include "dsp_ports_test_constants.hpp"

namespace {

using api::PortFailure;

/// The answer to the factory sound after the change.
template <typename Change>
// uses-cert: stamp GOLD 3717-DCF8-036C-165B
std::expected<void, PortFailure> appliedAfter(Change change)
{
    dsp_ports::FactorySound factory;
    dsp_ports::SoundView sound = *factory.current();
    change(sound);
    return factory.apply(sound);
}

/// True when the changed sound is refused.
template <typename Change>
// uses-cert: stamp GOLD 9D69-6506-EB05-1768
bool refused(Change change)
{
    const auto applied = appliedAfter(change);
    return !applied && applied.error() == PortFailure::Rejected;
}

}  // namespace

/// The bands and levels of program v5, not those of the legacy profile.
// uses-cert: stamp GOLD EAF8-1FDF-55DC-6F4F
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
// uses-cert: stamp GOLD 306E-A9F2-00D1-F2AB
TEST(FactorySound, AcceptsItsOwnSound)
{
    EXPECT_TRUE(appliedAfter([](auto&) {}));
}

/// Any change of any band or level is refused.
// uses-cert: stamp GOLD 0349-1CC3-C565-4D97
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
// uses-cert: stamp GOLD BDB0-E803-80D3-AC8C
TEST(FactorySound, IgnoresTheLockedMark)
{
    EXPECT_TRUE(appliedAfter([](auto& s) { s.eq.front().locked = false; }));
}

/// A gain or Q off by 0.01, as a rounding of the app gives, is the same
/// sound; more is a change.
// uses-cert: stamp GOLD 0783-2BD6-EBCC-5A98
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
