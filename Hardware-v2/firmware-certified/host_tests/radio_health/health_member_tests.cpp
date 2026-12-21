// uses-cert: stamp-file GOLD 96C5-2FC0-8DAA-9CCE
/// @file
/// Exact text of the "radio" member of the health card.

#include <gtest/gtest.h>

#include "boot/json_constants.hpp"
#include "health_test_constants.hpp"
#include "radio_health/health_member.hpp"

namespace {

using radio_health::renderRadioMember;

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

}  // namespace
