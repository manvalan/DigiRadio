// uses-cert: stamp-file GOLD 1CC2-0EBA-E7D7-4776
/// @file
/// Exact text of the "radio" member of the health card.

#include <gtest/gtest.h>

#include "../radio_core/fm_test_values.hpp"
#include "health_test_constants.hpp"
#include "radio_health/health_member.hpp"

namespace {

using radio_health::renderRadioMember;

/// The DAB measure of the sample ensemble.
// uses-cert: stamp GOLD D2CD-3106-E0D6-DE63
radio::DabSignal sampleDab()
{
    return radio::DabSignal{
        .levels = {radio_test::kSampleDabRssi, radio_test::kSampleDabSnr,
                   radio_test::kSampleDabCnr},
        .fic = {radio_test::kSampleFicQuality, radio_test::kSampleFicErrors,
                true},
        .lock = {radio::Acquisition::Acquired,
                 radio::SignalValidity::Valid, radio_test::kSampleDabIndex}};
}

/// A powered radio that booted the firmware of the given band.
// uses-cert: stamp GOLD B634-9FAC-3ABA-69DF
radio::RadioHealth bootedRadio(const radio::Band band)
{
    radio::RadioHealth health{};
    health.analog = radio::AnalogSupply::On;
    health.chip = radio::RadioBoot{band, radio::ChipRun::Booted,
                                   radio_test::kSampleBootTime};
    return health;
}

/// The FM measure of the sample channel.
// uses-cert: stamp GOLD BF3A-E9D3-CE80-D87E
radio::FmSignal sampleFm()
{
    return radio::FmSignal{.rssi = {radio_test::kSampleFmRssi},
                           .snr =
                               core::Level<core::dB>{radio_test::kSampleFmSnr},
                           .frequency =
                               radio_test::kiloHertz(
                               radio_test::kSampleFmKhz)};
}

// uses-cert: stamp GOLD CAF6-7242-7646-F154
TEST(RadioMember, saysOnlyThatTheAnalogSideIsOff)
{
    radio::RadioHealth health{};
    health.chip.run = radio::ChipRun::Booted;
    health.lastError = radio::RadioError::Bus;
    EXPECT_EQ(renderRadioMember(health), R"({"analog":false})");
}

// uses-cert: stamp GOLD B0CA-07EA-4E89-CFC3
TEST(RadioMember, tellsTheBandAndTheBootOfAPoweredRadio)
{
    radio::RadioHealth health{};
    health.analog = radio::AnalogSupply::On;
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"none","booted":false,"boot_ms":0})");
    health.chip = radio::RadioBoot{radio::Band::Fm, radio::ChipRun::Booted,
                                   radio_test::kSampleBootTime};
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"fm","booted":true,"boot_ms":260})");
}

// uses-cert: stamp GOLD 4F8F-F20A-F811-D016
TEST(RadioMember, showsTheFmMeasureWithItsSign)
{
    radio::RadioHealth health = bootedRadio(radio::Band::Fm);
    health.fm = sampleFm();
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"fm","booted":true,"boot_ms":260,)"
              R"("rssi":-3,"snr":-12,"freq_khz":104500})");
}

// uses-cert: stamp GOLD EA00-F36A-2260-3560
TEST(RadioMember, hidesTheMeasureOfTheOtherBand)
{
    radio::RadioHealth health = bootedRadio(radio::Band::Dab);
    health.fm = sampleFm();
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"dab","booted":true,"boot_ms":260})");
}

// uses-cert: stamp GOLD 12AD-3F1B-D8BE-9A45
TEST(RadioMember, showsTheDabMeasureWithItsChannel)
{
    radio::RadioHealth health = bootedRadio(radio::Band::Dab);
    health.dab = sampleDab();
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"dab","booted":true,"boot_ms":260,)"
              R"("rssi":41,"snr":-5,"cnr":14,"fic_quality":98,)"
              R"("fic_err":700,"channel":"12C"})");
}

// uses-cert: stamp GOLD F7AA-609D-1790-93B8
TEST(RadioMember, leavesOutAChannelThatIsNotInThePlan)
{
    radio::RadioHealth health = bootedRadio(radio::Band::Dab);
    health.dab = sampleDab();
    health.dab->lock.tunedIndex = radio_test::kUnknownDabIndex;
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"dab","booted":true,"boot_ms":260,)"
              R"("rssi":41,"snr":-5,"cnr":14,"fic_quality":98,)"
              R"("fic_err":700})");
}

// uses-cert: stamp GOLD 4D90-B1DE-9301-09FA
TEST(RadioMember, addsTheErrorLastWhenThereIsOne)
{
    radio::RadioHealth health = bootedRadio(radio::Band::Fm);
    health.fm = sampleFm();
    health.lastError = radio::RadioError::ChipMute;
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"fm","booted":true,"boot_ms":260,)"
              R"("rssi":-3,"snr":-12,"freq_khz":104500,)"
              R"("error":"chip_mute"})");
}

// uses-cert: stamp GOLD DBA8-BEE3-CF76-3671
TEST(RadioMember, addsTheErrorAlsoWithoutAMeasure)
{
    radio::RadioHealth health{};
    health.analog = radio::AnalogSupply::On;
    health.lastError = radio::RadioError::ImageMissing;
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"none","booted":false,"boot_ms":0,)"
              R"("error":"image_missing"})");
}

/// The store is in the ESP32 flash: it shows with the analog side off.
// uses-cert: stamp GOLD 2078-ED30-0BEE-A7F9
TEST(RadioMember, showsTheStoreAlsoWithTheAnalogSideOff)
{
    radio::RadioHealth health{};
    health.images = radio::ImagesReport{radio::SourceChoice::internal(
        radio::FallbackReason::Priority)};
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":false,"store":{"state":"absent",)"
              R"("source":"internal",)"
              R"("reason":"priority"}})");
}

/// With a powered radio the store closes the object.
// uses-cert: stamp GOLD 8367-D45B-E3F0-B8E4
TEST(RadioMember, addsTheStoreLastForAPoweredRadio)
{
    radio::RadioHealth health{};
    health.analog = radio::AnalogSupply::On;
    health.lastError = radio::RadioError::ImageMissing;
    health.images = radio::ImagesReport{radio::SourceChoice::internal(
        radio::FallbackReason::Priority)};
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"none","booted":false,"boot_ms":0,)"
              R"("error":"image_missing","store":{"state":"absent",)"
              R"("source":"internal",)"
              R"("reason":"priority"}})");
}

}  // namespace
