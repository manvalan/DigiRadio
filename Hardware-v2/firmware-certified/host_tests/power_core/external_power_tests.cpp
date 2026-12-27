// uses-cert: stamp-file GOLD 2B5A-AC1E-5015-A425
/// @file
/// Host tests of the query of the external power: present, absent, or
/// unknown when nothing fresh was read (tasto-lungo-sonno.md, section 3,
/// point 2, agreed with A).

#include <gtest/gtest.h>

#include "external_power_test_constants.hpp"
#include "power/external_power.hpp"
#include "power/power_constants.hpp"
#include "power/power_status.hpp"

namespace {

using power::ExternalPower;
using power::InputSource;
using power_test::kReadingTaken;

/// A status whose charger read that input at kReadingTaken.
// uses-cert: stamp GOLD E9D0-2842-6AF1-B75E
power::PowerStatus readingOf(InputSource source)
{
    power::PowerStatus status;
    status.reading = power::ChargerReading{
        .status = power::ChargerStatus{.phase = power::ChargePhase::NotCharging,
                                       .input = power::InputPower::Good,
                                       .faults = {},
                                       .source = source},
        .takenAt = kReadingTaken};
    return status;
}

/// The answer for that input with a fresh reading.
// uses-cert: stamp GOLD C78A-FFAE-6031-BF64
ExternalPower freshFor(InputSource source)
{
    return power::externalPowerOf(readingOf(source), kReadingTaken);
}

}  // namespace

// uses-cert: stamp GOLD EB87-1817-D787-8521
TEST(ExternalPower, NoReadingIsUnknown)
{
    EXPECT_EQ(power::externalPowerOf(power::PowerStatus{}, kReadingTaken),
              ExternalPower::Unknown);
}

// uses-cert: stamp GOLD F72F-FBF8-7DE0-F63B
TEST(ExternalPower, AnOldReadingIsUnknown)
{
    const power::PowerStatus status = readingOf(InputSource::Adapter);
    const auto limit = kReadingTaken + power::kExternalPowerFresh;

    EXPECT_EQ(power::externalPowerOf(status, limit), ExternalPower::Present);
    EXPECT_EQ(power::externalPowerOf(status, limit + power_test::kOneMs),
              ExternalPower::Unknown);
}

// uses-cert: stamp GOLD B134-5A27-872A-9E5B
TEST(ExternalPower, OtgIsAbsent)
{
    EXPECT_EQ(freshFor(InputSource::Otg), ExternalPower::Absent);
    EXPECT_EQ(freshFor(InputSource::None), ExternalPower::Absent);
}

// uses-cert: stamp GOLD 0DC8-AC72-363A-1FD9
TEST(ExternalPower, AnAdapterIsPresent)
{
    EXPECT_EQ(freshFor(InputSource::Adapter), ExternalPower::Present);
    EXPECT_EQ(freshFor(InputSource::UsbHost), ExternalPower::Present);
    EXPECT_EQ(freshFor(InputSource::Other), ExternalPower::Present);
}
