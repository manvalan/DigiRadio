// uses-cert: stamp-file GOLD 2873-833B-F467-BE7D
/// @file
/// Host tests of the translation between app profile and DSP values.

#include <gtest/gtest.h>

#include "audio_test_profile.hpp"
#include "dsp_ports/profile_mapping.hpp"
#include "dsp_ports_test_constants.hpp"

namespace {

using api::AudioSource;
using api::PortFailure;
using dsp::DspError;
using dsp::SourceIndex;

/// Settings of a chip on this input at the asked volume.
// uses-cert: stamp GOLD 591F-C891-372F-D782
dsp::AudioSettings on(SourceIndex input)
{
    return {dsp_ports::test::kAskedDb, false, input};
}

/// A profile the device can apply.
// uses-cert: stamp GOLD 3523-0B90-6A1F-9640
api::AudioProfileView appliable()
{
    api::AudioProfileView profile = api_test::factoryProfile();
    profile.master = {
        dsp_ports::test::kAskedDb, dsp_ports::test::kAskedDb};
    return profile;
}

/// True when the profile is appliable after the change.
template <typename Change>
// uses-cert: stamp GOLD 1159-A6EE-5673-9D8F
bool appliableAfter(Change change)
{
    api::AudioProfileView profile = appliable();
    change(profile);
    return dsp_ports::canApply(profile);
}

}  // namespace

/// Volume on both channels, source by name, the factory equalizer.
// uses-cert: stamp GOLD 4692-B076-62C1-B4A8
TEST(ProfileMapping, ShowsTheSettingsOfTheChip)
{
    const auto seen = dsp_ports::profileOf(on(SourceIndex::Radio));
    ASSERT_TRUE(seen);
    const auto factory = api_test::factoryProfile();
    EXPECT_EQ(seen->source, AudioSource::Radio);
    EXPECT_EQ(seen->master.leftDb, dsp_ports::test::kAskedDb);
    EXPECT_EQ(seen->master.rightDb, dsp_ports::test::kAskedDb);
    EXPECT_TRUE(dsp_ports::canApply(*seen));
    EXPECT_EQ(seen->eq.front().locked, factory.eq.front().locked);
    EXPECT_FALSE(seen->eq.back().locked);
    EXPECT_EQ(seen->enhancements.bassLevel, factory.enhancements.bassLevel);
}

/// The three inputs with a name, both ways; the ESP32 input has none.
// uses-cert: stamp GOLD 7124-DEE1-4927-9626
TEST(ProfileMapping, NamesTheInputs)
{
    EXPECT_EQ(dsp_ports::profileOf(on(SourceIndex::Bluetooth))->source,
              AudioSource::Bluetooth);
    EXPECT_EQ(dsp_ports::profileOf(on(SourceIndex::Beep))->source,
              AudioSource::Beep);
    EXPECT_EQ(dsp_ports::profileOf(on(SourceIndex::Esp32)).error(),
              PortFailure::Unavailable);
    EXPECT_EQ(dsp_ports::inputOf(AudioSource::Radio), SourceIndex::Radio);
    EXPECT_EQ(dsp_ports::inputOf(AudioSource::Bluetooth),
              SourceIndex::Bluetooth);
    EXPECT_EQ(dsp_ports::inputOf(AudioSource::Beep), SourceIndex::Beep);
}

/// Unequal or too loud channels cannot be applied.
// uses-cert: stamp GOLD 8F8F-8209-D111-B1C1
TEST(ProfileMapping, RefusesVolumesTheChipCannotDo)
{
    EXPECT_TRUE(dsp_ports::canApply(appliable()));
    EXPECT_FALSE(appliableAfter([](auto& profile) {
        profile.master.rightDb = dsp_ports::test::kOtherDb;
    }));
    EXPECT_FALSE(appliableAfter([](auto& profile) {
        profile.master = {
            dsp_ports::test::kTooLoudDb, dsp_ports::test::kTooLoudDb};
    }));
}

/// Any change of the equalizer or of the enhancements is refused.
// uses-cert: stamp GOLD E032-3679-65B2-C34F
TEST(ProfileMapping, RefusesAChangedSound)
{
    using namespace dsp_ports::test;
    EXPECT_FALSE(appliableAfter(
        [](auto& profile) { profile.eq.back().gainDb = kOtherGainDb; }));
    EXPECT_FALSE(appliableAfter(
        [](auto& profile) { profile.eq.back().centerHz = kOtherCenterHz; }));
    EXPECT_FALSE(appliableAfter(
        [](auto& profile) { profile.eq.back().q = kOtherQ; }));
    EXPECT_FALSE(appliableAfter([](auto& profile) {
        profile.enhancements.stereoLevel = kSomeLevel;
    }));
    EXPECT_FALSE(appliableAfter([](auto& profile) {
        profile.enhancements.bassLevel = kSomeLevel;
    }));
}

/// The app never sends locked back, so it is not compared.
// uses-cert: stamp GOLD ECEA-C773-6BC6-3573
TEST(ProfileMapping, IgnoresTheLockedMark)
{
    EXPECT_TRUE(appliableAfter(
        [](auto& profile) { profile.eq.front().locked = false; }));
}

/// Every cause of a failed command has its answer for the app.
// uses-cert: stamp GOLD 7C98-2AD5-4898-83BA
TEST(ProfileMapping, MapsTheFailures)
{
    using dsp_ports::portFailureOf;
    EXPECT_EQ(portFailureOf(DspError::NotPowered), PortFailure::AnalogOff);
    EXPECT_EQ(portFailureOf(DspError::Timeout), PortFailure::Timeout);
    EXPECT_EQ(portFailureOf(DspError::OutcomeUnknown), PortFailure::Timeout);
    EXPECT_EQ(portFailureOf(DspError::Busy), PortFailure::Unavailable);
    EXPECT_EQ(portFailureOf(DspError::BadArgument), PortFailure::Rejected);
    EXPECT_EQ(portFailureOf(DspError::Unhealthy), PortFailure::Rejected);
    EXPECT_EQ(portFailureOf(DspError::Spi), PortFailure::Rejected);
}
