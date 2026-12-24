// uses-cert: stamp-file GOLD 1562-F5B1-C512-7A1B
/// @file
/// Exact text of the "radio" member of the health card.

#include <gtest/gtest.h>

#include "../radio_core/fm_test_values.hpp"
#include "health_test_constants.hpp"
#include "radio_health/health_member.hpp"

namespace {

using radio_health::renderRadioMember;

/// The DAB measure of the sample ensemble.
// uses-cert: stamp GOLD 73C3-A119-BF0D-797F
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
// uses-cert: stamp GOLD 383C-06B0-5F08-5252
radio::RadioHealth bootedRadio(const radio::Band band)
{
    radio::RadioHealth health{};
    health.analog = radio::AnalogSupply::On;
    health.chip = radio::RadioBoot{band, radio::ChipRun::Booted,
                                   radio_test::kSampleBootTime};
    return health;
}

/// The FM measure of the sample channel.
// uses-cert: stamp GOLD 3DEA-3E35-79FF-BE9A
radio::FmSignal sampleFm()
{
    return radio::FmSignal{.rssi = {radio_test::kSampleFmRssi},
                           .snr =
                               core::Level<core::dB>{radio_test::kSampleFmSnr},
                           .frequency =
                               radio_test::kiloHertz(
                               radio_test::kSampleFmKhz)};
}

// uses-cert: stamp GOLD 52C3-1BBD-B533-BAC0
TEST(RadioMember, saysOnlyThatTheAnalogSideIsOff)
{
    radio::RadioHealth health{};
    health.chip.run = radio::ChipRun::Booted;
    health.lastError = radio::RadioError::Bus;
    EXPECT_EQ(renderRadioMember(health), R"({"analog":false})");
}

// uses-cert: stamp GOLD 1E4C-1F55-3956-F6A4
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

// uses-cert: stamp GOLD 1C6E-C261-8D4C-B11A
TEST(RadioMember, showsTheFmMeasureWithItsSign)
{
    radio::RadioHealth health = bootedRadio(radio::Band::Fm);
    health.fm = sampleFm();
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"fm","booted":true,"boot_ms":260,)"
              R"("rssi":-3,"snr":-12,"freq_khz":104500})");
}

// uses-cert: stamp GOLD 8149-A414-539C-9029
TEST(RadioMember, hidesTheMeasureOfTheOtherBand)
{
    radio::RadioHealth health = bootedRadio(radio::Band::Dab);
    health.fm = sampleFm();
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"dab","booted":true,"boot_ms":260})");
}

// uses-cert: stamp GOLD 5ACA-6901-BD31-1EA0
TEST(RadioMember, showsTheDabMeasureWithItsChannel)
{
    radio::RadioHealth health = bootedRadio(radio::Band::Dab);
    health.dab = sampleDab();
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"dab","booted":true,"boot_ms":260,)"
              R"("rssi":41,"snr":-5,"cnr":14,"fic_quality":98,)"
              R"("fic_err":700,"channel":"12C"})");
}

// uses-cert: stamp GOLD AA00-B349-8749-B7A8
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

// uses-cert: stamp GOLD 16AC-5433-7B0C-9330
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

// uses-cert: stamp GOLD F601-D7ED-2E03-0A11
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
// uses-cert: stamp GOLD CF17-AE8B-F916-4F41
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
// uses-cert: stamp GOLD B3DA-3730-6284-8D3F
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
