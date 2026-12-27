// uses-cert: stamp-file GOLD 3040-8303-BA1B-E4B1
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

/// A status whose charger read that input, good or not, at kReadingTaken.
// uses-cert: stamp GOLD 96CB-10AF-49ED-52BB
power::PowerStatus readingOf(InputSource source, power::InputPower input)
{
    power::PowerStatus status;
    status.reading = power::ChargerReading{
        .status = power::ChargerStatus{.phase = power::ChargePhase::NotCharging,
                                       .input = input,
                                       .faults = {},
                                       .source = source},
        .takenAt = kReadingTaken};
    return status;
}

/// The answer for that input with a fresh reading.
// uses-cert: stamp GOLD 2A32-D511-CE16-DD09
ExternalPower freshFor(InputSource source)
{
    return power::externalPowerOf(
        readingOf(source, power::InputPower::Good), kReadingTaken);
}

}  // namespace

// uses-cert: stamp GOLD EB87-1817-D787-8521
TEST(ExternalPower, NoReadingIsUnknown)
{
    EXPECT_EQ(power::externalPowerOf(power::PowerStatus{}, kReadingTaken),
              ExternalPower::Unknown);
}

// uses-cert: stamp GOLD 4C13-8A2B-4078-524A
TEST(ExternalPower, AnOldReadingIsUnknown)
{
    const power::PowerStatus status =
        readingOf(InputSource::Adapter, power::InputPower::Good);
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

/// An adapter the charger does not call good does not feed the board.
// uses-cert: stamp GOLD E45B-8E81-10F1-FCE4
TEST(ExternalPower, AnInputThatIsNotGoodIsAbsent)
{
    const power::PowerStatus status =
        readingOf(InputSource::Adapter, power::InputPower::NotGood);

    EXPECT_EQ(power::externalPowerOf(status, kReadingTaken),
              ExternalPower::Absent);
}
