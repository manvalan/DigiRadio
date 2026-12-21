// uses-cert: stamp-file GOLD 4684-D4C0-FC0B-8A63
/// @file
/// Exact text of the "radio" member of the health card.

#include <gtest/gtest.h>

#include "boot/json_constants.hpp"
#include "health_test_constants.hpp"
#include "radio_health/health_member.hpp"

namespace {

using radio_health::RadioDetail;
using radio_health::renderRadioMember;

/// The DAB measure of the sample ensemble.
// uses-cert: stamp GOLD E2A6-72BD-200E-7730
radio::DabSignal sampleDab()
{
    return radio::DabSignal{
        .levels = {radio_test::kSampleDabRssi, radio_test::kSampleDabSnr,
                   radio_test::kSampleDabCnr},
        .fic = {radio_test::kSampleFicQuality, radio_test::kSampleFicErrors,
                true},
        .lock = {true, true, radio_test::kSampleDabIndex}};
}

/// A powered radio that booted the firmware of the given band.
// uses-cert: stamp GOLD 1660-34ED-AD27-ECFB
radio::RadioHealth bootedRadio(const radio::RadioBand band)
{
    radio::RadioHealth health{};
    health.analog = true;
    health.chip = radio::RadioBoot{band, true, radio_test::kSampleBootMs};
    return health;
}

/// The FM measure of the sample channel.
// uses-cert: stamp GOLD 2306-7776-9866-FE91
radio::FmSignal sampleFm()
{
    return radio::FmSignal{.rssiDbuv = radio_test::kSampleFmRssi,
                           .snrDb = radio_test::kSampleFmSnr,
                           .frequencyKhz = radio_test::kSampleFmKhz};
}

// uses-cert: stamp GOLD 82D6-C8E0-3388-FF98
TEST(RadioMember, saysOnlyThatTheAnalogSideIsOff)
{
    radio::RadioHealth health{};
    health.chip.booted = true;
    health.lastError = radio::RadioError::Bus;
    EXPECT_EQ(renderRadioMember(health), R"({"analog":false})");
    EXPECT_EQ(renderRadioMember(health), boot::kJsonRadioAnalogOff);
}

// uses-cert: stamp GOLD 8010-F007-786B-D215
TEST(RadioMember, tellsTheBandAndTheBootOfAPoweredRadio)
{
    radio::RadioHealth health{};
    health.analog = true;
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"none","booted":false,"boot_ms":0})");
    health.chip = radio::RadioBoot{radio::RadioBand::Fm, true,
                                   radio_test::kSampleBootMs};
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"fm","booted":true,"boot_ms":260})");
}

// uses-cert: stamp GOLD 64A1-0776-3957-CDD5
TEST(RadioMember, showsTheFmMeasureWithItsSign)
{
    radio::RadioHealth health = bootedRadio(radio::RadioBand::Fm);
    health.fm = sampleFm();
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"fm","booted":true,"boot_ms":260,)"
              R"("rssi":-3,"snr":-12,"freq_khz":104500})");
}

// uses-cert: stamp GOLD 9A6D-894C-62C4-CDF8
TEST(RadioMember, hidesTheMeasureOfTheOtherBand)
{
    radio::RadioHealth health = bootedRadio(radio::RadioBand::Dab);
    health.fm = sampleFm();
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"dab","booted":true,"boot_ms":260})");
}

// uses-cert: stamp GOLD BDA3-4C47-E4AA-7C67
TEST(RadioMember, showsTheDabMeasureWithItsChannel)
{
    radio::RadioHealth health = bootedRadio(radio::RadioBand::Dab);
    health.dab = sampleDab();
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"dab","booted":true,"boot_ms":260,)"
              R"("rssi":41,"snr":-5,"cnr":14,"fic_quality":98,)"
              R"("fic_err":700,"channel":"12C"})");
}

// uses-cert: stamp GOLD AA01-F30D-55CD-58C2
TEST(RadioMember, leavesOutAChannelThatIsNotInThePlan)
{
    radio::RadioHealth health = bootedRadio(radio::RadioBand::Dab);
    health.dab = sampleDab();
    health.dab->lock.tunedIndex = radio_test::kUnknownDabIndex;
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"dab","booted":true,"boot_ms":260,)"
              R"("rssi":41,"snr":-5,"cnr":14,"fic_quality":98,)"
              R"("fic_err":700})");
}

// uses-cert: stamp GOLD B5AB-CC8A-2C32-F88B
TEST(RadioMember, addsTheErrorLastWhenThereIsOne)
{
    radio::RadioHealth health = bootedRadio(radio::RadioBand::Fm);
    health.fm = sampleFm();
    health.lastError = radio::RadioError::ChipMute;
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"fm","booted":true,"boot_ms":260,)"
              R"("rssi":-3,"snr":-12,"freq_khz":104500,)"
              R"("error":"chip_mute"})");
}

// uses-cert: stamp GOLD 78BB-9D05-1D45-82D0
TEST(RadioMember, addsTheErrorAlsoWithoutAMeasure)
{
    radio::RadioHealth health{};
    health.analog = true;
    health.lastError = radio::RadioError::ImageMissing;
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"none","booted":false,"boot_ms":0,)"
              R"("error":"image_missing"})");
}

/// The store is in the ESP32 flash: it shows with the analog side off.
// uses-cert: stamp GOLD C846-A584-0878-1397
TEST(RadioMember, showsTheStoreAlsoWithTheAnalogSideOff)
{
    radio::RadioHealth health{};
    health.store = radio::StoreReport{};
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":false,"store":{"state":"absent"}})");
}

/// With a powered radio the store closes the object.
// uses-cert: stamp GOLD 4437-1E9A-D43C-C817
TEST(RadioMember, addsTheStoreLastForAPoweredRadio)
{
    radio::RadioHealth health{};
    health.analog = true;
    health.lastError = radio::RadioError::ImageMissing;
    health.store = radio::StoreReport{};
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"none","booted":false,"boot_ms":0,)"
              R"("error":"image_missing","store":{"state":"absent"}})");
}

/// Over the BLE the analog side off says so, with the store state alone.
// uses-cert: stamp GOLD B4B3-8086-08C7-0C5D
TEST(BriefRadioMember, saysTheAnalogSideIsOffAndTheStoreState)
{
    radio::RadioHealth health{};
    health.lastError = radio::RadioError::Bus;
    health.store = radio::StoreReport{};
    EXPECT_EQ(renderRadioMember(health, RadioDetail::Brief),
              R"({"analog":false,"store":"absent"})");
}

/// A powered radio leaves out the analog flag, the measures and the images.
// uses-cert: stamp GOLD CE5B-774F-42CD-0CAA
TEST(BriefRadioMember, keepsBandBootErrorAndStoreState)
{
    radio::RadioHealth health = bootedRadio(radio::RadioBand::Fm);
    health.fm = sampleFm();
    health.lastError = radio::RadioError::ChipMute;
    health.store = radio::StoreReport{radio::StoreState::CrcBad, {}};
    EXPECT_EQ(renderRadioMember(health, RadioDetail::Brief),
              R"({"band":"fm","booted":true,"error":"chip_mute",)"
              R"("store":"crc_bad"})");
}

/// Without a failure and without an inspection only the boot shows.
// uses-cert: stamp GOLD 864B-9172-4A60-9895
TEST(BriefRadioMember, hasNoErrorOrStoreWhenThereIsNone)
{
    radio::RadioHealth health{};
    health.analog = true;
    EXPECT_EQ(renderRadioMember(health, RadioDetail::Brief),
              R"({"band":"none","booted":false})");
}

}  // namespace
