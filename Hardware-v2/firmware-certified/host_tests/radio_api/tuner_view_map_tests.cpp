// uses-cert: stamp-file GOLD 1A1B-0D4E-B7ED-7C76
/// @file
/// Host tests of the views of the radio values.

#include <gtest/gtest.h>

#include <array>

#include "../radio_core/fm_test_values.hpp"
#include "radio_api/tuner_view_map.hpp"
#include "radio_api_samples.hpp"

namespace {

using radio_api::serviceViewsOf;
using radio_api::statusViewOf;

/// A booted radio on FM with a valid channel.
// uses-cert: stamp GOLD 6A10-CC1C-081C-8103
radio::RadioHealth fmHealth()
{
    radio::RadioHealth health{};
    health.analog = radio::AnalogSupply::On;
    health.chip = {radio::Band::Fm, radio::ChipRun::Booted};
    health.fm = radio::FmSignal{
        .rssi = {radio_api_test::kRssi},
        .snr = core::Level<core::dB>{radio_api_test::kSnr},
        .carrier = {.offset = core::Deviation<core::ppm>(
                        radio_api_test::kFreqOffPpm)},
        .validity = radio::SignalValidity::Valid,
        .frequency = radio_test::kiloHertz(radio_api_test::kFmKhz)};
    return health;
}

/// A booted radio on DAB with an acquired ensemble.
// uses-cert: stamp GOLD F2A8-B6E7-8D6A-1386
radio::RadioHealth dabHealth()
{
    radio::RadioHealth health{};
    health.analog = radio::AnalogSupply::On;
    health.chip = {radio::Band::Dab, radio::ChipRun::Booted};
    health.dab = radio::DabSignal{
        .levels = {radio_api_test::kRssi,
                   core::Level<core::dB>{radio_api_test::kSnr},
                   core::Level<core::dB>{radio_api_test::kCnr}},
        .fic = {core::Ratio<core::percent>{radio_api_test::kFicQuality}, 0,
                false},
        .lock = {radio::Acquisition::Acquired,
                 radio::SignalValidity::Valid,
                 radio::DabChannelIndex{radio_api_test::kDabIndex}}};
    return health;
}

// uses-cert: stamp GOLD CE4F-B654-2AB8-597C
TEST(TunerViewMap, showsNothingBootedWithTheAnalogSideOff)
{
    const api::TunerStatusView view = statusViewOf(radio::RadioHealth{});
    EXPECT_FALSE(view.booted);
    EXPECT_FALSE(view.locked);
    EXPECT_EQ(view.band, api::TunerBand::Fm);
    EXPECT_EQ(view.volume, 0);
    EXPECT_FALSE(view.fm.has_value());
    EXPECT_FALSE(view.dab.has_value());
}

// uses-cert: stamp GOLD 18AD-8797-3281-DF49
TEST(TunerViewMap, showsTheFmMeasure)
{
    const api::TunerStatusView view = statusViewOf(fmHealth());
    EXPECT_TRUE(view.booted);
    EXPECT_TRUE(view.locked);
    EXPECT_EQ(view.volume, radio_api_test::kBootedVolume);
    EXPECT_FALSE(view.dab.has_value());
    ASSERT_TRUE(view.fm.has_value());
    EXPECT_EQ(view.fm->signal.frequencyKhz, radio_api_test::kFmKhz);
    EXPECT_EQ(view.fm->signal.rssiDbuv, radio_api_test::kRssi);
    EXPECT_EQ(view.fm->signal.snrDb, radio_api_test::kSnr);
    EXPECT_EQ(view.fm->signal.freqOff->value(), radio_api_test::kFreqOffPpm);
    EXPECT_FALSE(view.fm->signal.stereo.has_value());
    EXPECT_TRUE(view.fm->rds.stationName.empty());
}

// uses-cert: stamp GOLD 8D5C-3B8F-B7BF-C350
TEST(TunerViewMap, showsTheDabMeasure)
{
    const api::TunerStatusView view = statusViewOf(dabHealth());
    EXPECT_EQ(view.band, api::TunerBand::Dab);
    EXPECT_TRUE(view.locked);
    EXPECT_EQ(view.volume, radio_api_test::kBootedVolume);
    EXPECT_FALSE(view.fm.has_value());
    ASSERT_TRUE(view.dab.has_value());
    EXPECT_EQ(view.dab->signal.freqIndex, radio_api_test::kDabIndex);
    EXPECT_EQ(view.dab->signal.ficQuality, radio_api_test::kFicQuality);
    EXPECT_EQ(view.dab->signal.cnrDb, radio_api_test::kCnr);
    EXPECT_EQ(view.dab->signal.rssiDbuv, radio_api_test::kRssi);
    EXPECT_FALSE(view.dab->programme.serviceId.has_value());
}

// uses-cert: stamp GOLD 3F35-804D-DB4E-F9A3
TEST(TunerViewMap, showsTheServiceOnAir)
{
    api::TunerStatusView view = statusViewOf(dabHealth());
    radio::ProgrammeMetadata metadata;
    metadata.onAir = radio::DabServiceRef{
        radio::DabServiceId{radio_api_test::kServiceId},
        radio::DabComponentId{radio_api_test::kComponentId}};
    radio_api::addProgramme(view, metadata);
    ASSERT_TRUE(view.dab.has_value());
    EXPECT_EQ(view.dab->programme.serviceId, radio_api_test::kServiceId);
    EXPECT_EQ(view.dab->programme.componentId,
              radio_api_test::kComponentId);
}

// uses-cert: stamp GOLD B1B6-D4EB-A93A-C17E
TEST(TunerViewMap, showsNoServiceWhenNonePlays)
{
    api::TunerStatusView view = statusViewOf(dabHealth());
    radio_api::addProgramme(view, radio::ProgrammeMetadata{});
    ASSERT_TRUE(view.dab.has_value());
    EXPECT_FALSE(view.dab->programme.serviceId.has_value());
    EXPECT_FALSE(view.dab->programme.componentId.has_value());
}

// uses-cert: stamp GOLD 71F1-2DE9-DB1C-B3A5
TEST(TunerViewMap, isNotLockedWithoutAValidMeasure)
{
    radio::RadioHealth fm = fmHealth();
    fm.fm->validity = radio::SignalValidity::Invalid;
    EXPECT_FALSE(statusViewOf(fm).locked);
    radio::RadioHealth dab = dabHealth();
    dab.dab->lock.acquisition = radio::Acquisition::Searching;
    EXPECT_FALSE(statusViewOf(dab).locked);
    dab.dab.reset();
    EXPECT_FALSE(statusViewOf(dab).locked);
}

// uses-cert: stamp GOLD A4BF-CF8F-E89F-69FD
TEST(TunerViewMap, listsTheFirstComponentOfEachService)
{
    radio::ServiceList list = radio_api_test::sampleList();
    radio::DabService silent{};
    silent.serviceId =
        radio::DabServiceId{radio_api_test::kEmptyServiceId};
    list.append(silent);
    const auto views = serviceViewsOf(list);
    ASSERT_EQ(views.size(), 1);
    EXPECT_EQ(views[0].serviceId, radio_api_test::kServiceId);
    EXPECT_EQ(views[0].componentId, radio_api_test::kComponentId);
    EXPECT_EQ(views[0].label, radio_api_test::kLabel);
}

/// Name and text go out as their UTF-8; nothing heard, nothing sent.
// uses-cert: stamp GOLD 292A-A2B5-1EB2-1B7E
TEST(TunerViewMap, mapsTheRdsTexts)
{
    const std::array<std::byte, 2> bytes{std::byte{'h'}, std::byte{'i'}};
    radio::RdsSnapshot snapshot{};
    EXPECT_TRUE(radio_api::rdsViewOf(snapshot).stationName.empty());
    snapshot.name = radio::PsName::fromEbuLatin(bytes);
    snapshot.text = radio::RadioText::fromEbuLatin(bytes);
    snapshot.item.title = snapshot.text;
    const api::FmRdsView view = radio_api::rdsViewOf(snapshot);
    EXPECT_EQ(view.stationName, "hi");
    EXPECT_EQ(view.radiotext, "hi");
    EXPECT_EQ(view.rtPlus.title, api::UiText{"hi"});
    EXPECT_EQ(view.rtPlus.artist, api::UiText{""});
}

}  // namespace
