// uses-cert: stamp-file GOLD 82D1-F8F6-49A4-D006
/// @file
/// Host tests of the check of the factory identifier, fed by the real
/// EEPROM driver over a fake bus.

#include <algorithm>
#include <expected>
#include <span>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "diag_board/eui64_check.hpp"
#include "diag_board_test_constants.hpp"
#include "expect_reading.hpp"
#include "fake_eeprom_bus.hpp"
#include "fake_spi_nor.hpp"
#include "storage/eeprom24.hpp"
#include "storage_test_constants.hpp"

namespace {

using diag::Eui64Check;
using diag::Outcome;
using diag_test::expectReading;
using platform::PlatformError;

/// Uptime of the read.
constexpr core::Instant<core::ms> kAt{diag_test::kFirstReadAt};

/// The real driver over a fake EEPROM, and the check it feeds.
// uses-cert: stamp GOLD DD32-30FA-0603-4E20
struct Rig {
    /// The fake bus and device; its memory starts all zero.
    storage_test::FakeEepromBus bus;
    /// Clock and scheduler.
    storage_test::FakeTime time;
    /// The real driver.
    storage::Eeprom24 eeprom{{bus, time, time}};
    /// Check under test.
    Eui64Check check;

    /// Reads the identifier and tells the check.
    // uses-cert: stamp GOLD 85C0-6507-A1DB-C25E
    void readOnce()
    {
        check.onRead(eeprom.readEui64(), kAt);
    }
};

/// Puts the bytes where the factory puts the identifier.
// uses-cert: stamp GOLD 1C53-13E2-3794-247D
void preload(Rig& rig, std::span<const std::uint8_t> bytes)
{
    std::ranges::copy(bytes, rig.bus.memory().begin() +
                                 storage::kEepromEuiAddress);
}

}  // namespace

// uses-cert: stamp GOLD 9C21-E326-E246-5A50
TEST(Eui64Check, IsNotReadBeforeARead)
{
    const Eui64Check check;
    expectReading(check, Outcome::NotRun, "not_read");
}

// uses-cert: stamp GOLD 54FD-26DB-8223-2B0D
TEST(Eui64Check, PassesForAProgrammedEepromWithTheTimeOfTheRead)
{
    Rig rig;
    preload(rig, storage_test::kEui);
    rig.readOnce();
    expectReading(rig.check, Outcome::Passed, "ok");
    EXPECT_EQ(rig.check.read().takenAtMs, diag_test::kFirstReadMs);
}

// uses-cert: stamp GOLD CEFF-ACAE-D580-9A37
TEST(Eui64Check, FailsWithTheErrorOfTheBus)
{
    const std::pair<PlatformError, std::string_view> cases[] = {
        {PlatformError::Nack, "nack"},
        {PlatformError::Timeout, "bus_error"},
        {PlatformError::Busy, "bus_error"}};
    for (const auto& [error, word] : cases) {
        Rig rig;
        rig.bus.faults().reading = error;
        rig.readOnce();
        expectReading(rig.check, Outcome::Failed, word);
        EXPECT_EQ(rig.check.read().takenAtMs, diag_test::kFirstReadMs);
    }
}

// uses-cert: stamp GOLD C454-06E3-C08F-AE79
TEST(Eui64Check, FailsForAShortRead)
{
    Rig rig;
    preload(rig, storage_test::kEui);
    rig.bus.faults().shortBy = 1;
    rig.readOnce();
    expectReading(rig.check, Outcome::Failed, "short_read");
}

/// The emulator answers at 0x50 with an EEPROM that holds nothing: the
/// driver refuses its bytes with BadArgument, which is not a bad argument
/// of the caller but a blank identifier.
// uses-cert: stamp GOLD 920C-98DE-8621-51AE
TEST(Eui64Check, ReadsBlankWhereTheDriverAnswersBadArgument)
{
    for (const auto& blank : {storage_test::kEuiHigh, storage_test::kEuiLow}) {
        Rig rig;
        preload(rig, blank);
        EXPECT_EQ(rig.eeprom.readEui64().error(), PlatformError::BadArgument);
        rig.readOnce();
        expectReading(rig.check, Outcome::Failed, "blank");
    }
}
