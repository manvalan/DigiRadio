// uses-cert: stamp-file GOLD 6290-A012-0527-8C90
/// @file
/// Host tests of the cable as the USB sees it: VBUS_GD of the charger.

#include <gtest/gtest.h>

#include <optional>

#include "power/power_status.hpp"
#include "usb/cable.hpp"

namespace {

/// A status whose charger answered, with this VBUS reading.
// uses-cert: stamp GOLD 2A82-89D8-3C2A-6AF1
power::PowerStatus readStatus(std::optional<power::VbusPresence> vbus)
{
    power::PowerStatus status;
    status.reading = power::ChargerReading{power::ChargerStatus{}, vbus};
    return status;
}

}  // namespace

/// Before the first round the charger was not read: nothing is known.
// uses-cert: stamp GOLD D68B-BFF6-01F6-6652
TEST(UsbCable, IsUnknownBeforeTheFirstRound)
{
    EXPECT_EQ(usb::cableOf(power::PowerStatus{}), usb::CableState::Unknown);
}

/// The charger answered but VBUS_GD could not be read.
// uses-cert: stamp GOLD 21E9-F563-0180-F193
TEST(UsbCable, IsUnknownWhenVbusWasNotRead)
{
    EXPECT_EQ(usb::cableOf(readStatus(std::nullopt)),
              usb::CableState::Unknown);
}

/// VBUS_GD set: a cable brings VBUS.
// uses-cert: stamp GOLD 536C-085F-39C3-BF70
TEST(UsbCable, IsPresentWithVbus)
{
    EXPECT_EQ(usb::cableOf(readStatus(power::VbusPresence::Present)),
              usb::CableState::Present);
}

/// VBUS_GD clear: no cable.
// uses-cert: stamp GOLD 2734-0A7F-4367-EBA3
TEST(UsbCable, IsAbsentWithoutVbus)
{
    EXPECT_EQ(usb::cableOf(readStatus(power::VbusPresence::Absent)),
              usb::CableState::Absent);
}
