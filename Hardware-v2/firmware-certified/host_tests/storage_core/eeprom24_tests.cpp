// uses-cert: stamp-file GOLD B31E-507A-DA16-99FD
/// @file
/// Host tests of the 24AA025E64 EEPROM driver.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "eeprom24_test_constants.hpp"
#include "fake_eeprom_bus.hpp"
#include "fake_spi_nor.hpp"
#include "storage/eeprom24.hpp"
#include "storage_test_constants.hpp"

namespace {

using platform::PlatformError;
using storage::changedPages;
using storage::EepromPageSet;
using Bytes = std::vector<std::uint8_t>;
using Frames = std::vector<Bytes>;

/// A driver over a fake EEPROM.
// uses-cert: stamp GOLD 138B-D2DD-A4E0-3483
struct Rig {
    /// The fake bus and device.
    storage_test::FakeEepromBus bus;
    /// Clock and scheduler.
    storage_test::FakeTime time;
    /// Driver under test.
    storage::Eeprom24 eeprom{{bus, time, time}};
};

/// Expects a failure with the given error.
template <typename Result>
// uses-cert: stamp GOLD 2805-DDD8-E8A3-EEF1
void expectError(const Result& result, PlatformError error)
{
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), error);
}

/// Bytes of a frame or range.
// uses-cert: stamp GOLD 438C-3FB3-93B4-905A
Bytes bytesOf(std::span<const std::uint8_t> raw)
{
    return {raw.begin(), raw.end()};
}

/// Puts the bytes into the memory of the device.
// uses-cert: stamp GOLD D400-6F22-F0BD-CFF4
void preload(Rig& rig, std::uint8_t address,
             std::span<const std::uint8_t> bytes)
{
    std::ranges::copy(bytes, rig.bus.memory().begin() + address);
}

}  // namespace

// uses-cert: stamp GOLD 64FB-97E3-414F-0490
TEST(Eeprom24ChangedPages, IsEmptyForEqualBytes)
{
    EXPECT_TRUE(changedPages(storage_test::kEepromData,
                             storage_test::kEepromData,
                             storage_test::kEepromAcross)
                    .none());
}

// uses-cert: stamp GOLD FC97-4F90-FE04-C512
TEST(Eeprom24ChangedPages, MarksOnlyThePageOfADifferentByte)
{
    const auto changed = changedPages(storage_test::kEepromData,
                                      storage_test::kEepromOneOff,
                                      storage_test::kEepromInPage);
    EXPECT_EQ(changed.count(), 1U);
    EXPECT_TRUE(changed.test(storage_test::kEepromInPageNumber));
}

// uses-cert: stamp GOLD 4522-A25F-4156-94AD
TEST(Eeprom24ChangedPages, MarksBothPagesOfARangeThatCrosses)
{
    const auto changed = changedPages(storage_test::kEepromBlank,
                                      storage_test::kEepromData,
                                      storage_test::kEepromAcross);
    EXPECT_EQ(changed.count(), 2U);
    EXPECT_TRUE(changed.test(1));
    EXPECT_TRUE(changed.test(2));
}

// uses-cert: stamp GOLD B3DA-4E4F-ABCA-E7AA
TEST(Eeprom24, ReadsFromTheWordAddress)
{
    Rig rig;
    preload(rig, storage_test::kEepromInPage, storage_test::kEepromData);
    Bytes out(storage_test::kEepromData.size());
    ASSERT_TRUE(rig.eeprom.read(storage_test::kEepromInPage, out));
    EXPECT_EQ(out, bytesOf(storage_test::kEepromData));
}

// uses-cert: stamp GOLD 88A2-1101-4595-D9D7
TEST(Eeprom24, AShortReadFails)
{
    Rig rig;
    rig.bus.faults().shortBy = 1;
    Bytes out(2);
    expectError(rig.eeprom.read(0, out), PlatformError::Driver);
}

// uses-cert: stamp GOLD 0985-8F84-5EFC-F485
TEST(Eeprom24, ABusErrorInReadIsReported)
{
    Rig rig;
    rig.bus.faults().reading = PlatformError::Nack;
    Bytes out(1);
    expectError(rig.eeprom.read(0, out), PlatformError::Nack);
}

// uses-cert: stamp GOLD 73CF-35E8-0115-ED4A
TEST(Eeprom24, RefusesAReadOfNothingOrBeyondTheDevice)
{
    Rig rig;
    Bytes out(storage_test::kEepromData.size());
    expectError(rig.eeprom.read(storage_test::kEepromNearEnd, out),
                PlatformError::BadArgument);
    expectError(rig.eeprom.read(0, {}), PlatformError::BadArgument);
    EXPECT_EQ(rig.bus.calls(), 0U);
}

// uses-cert: stamp GOLD 1ED9-6B97-09D5-6874
TEST(Eeprom24, ReadsTheEui64)
{
    Rig rig;
    preload(rig, storage::kEepromEuiAddress, storage_test::kEui);
    const auto eui = rig.eeprom.readEui64();
    ASSERT_TRUE(eui.has_value());
    EXPECT_TRUE(std::ranges::equal(eui->bytes(), storage_test::kEui));
}

// uses-cert: stamp GOLD 5898-4E82-C355-26BC
TEST(Eeprom24, ABlankEui64Fails)
{
    Rig rig;
    preload(rig, storage::kEepromEuiAddress, storage_test::kEuiHigh);
    expectError(rig.eeprom.readEui64(), PlatformError::BadArgument);
}

// uses-cert: stamp GOLD 8ED3-A5DA-CB1B-EB58
TEST(Eeprom24, AFailedEui64ReadKeepsItsError)
{
    Rig rig;
    rig.bus.faults().reading = PlatformError::Timeout;
    expectError(rig.eeprom.readEui64(), PlatformError::Timeout);
}

// uses-cert: stamp GOLD D612-9742-B88E-332E
TEST(Eeprom24, IdenticalDataIsNotWritten)
{
    Rig rig;
    preload(rig, storage_test::kEepromAcross, storage_test::kEepromData);
    ASSERT_TRUE(rig.eeprom.writeIfDifferent(storage_test::kEepromAcross,
                                            storage_test::kEepromData));
    EXPECT_TRUE(rig.bus.writes().empty());
    EXPECT_EQ(rig.bus.calls(), 1U);
}

// uses-cert: stamp GOLD 20A0-0C81-0CA3-A96D
TEST(Eeprom24, OneDifferentByteWritesOnePage)
{
    Rig rig;
    preload(rig, storage_test::kEepromInPage, storage_test::kEepromData);
    ASSERT_TRUE(rig.eeprom.writeIfDifferent(storage_test::kEepromInPage,
                                            storage_test::kEepromOneOff));
    EXPECT_EQ(rig.bus.writes(),
              Frames{bytesOf(storage_test::kEepromOneOffFrame)});
}

// uses-cert: stamp GOLD 28D0-8AC8-A318-5433
TEST(Eeprom24, ARangeOverTwoPagesWritesEachOfThem)
{
    Rig rig;
    ASSERT_TRUE(rig.eeprom.writeIfDifferent(storage_test::kEepromAcross,
                                            storage_test::kEepromData));
    const Frames expected{bytesOf(storage_test::kEepromFirstFrame),
                          bytesOf(storage_test::kEepromSecondFrame)};
    EXPECT_EQ(rig.bus.writes(), expected);
}

// uses-cert: stamp GOLD 207E-5CB1-8945-8E78
TEST(Eeprom24, APageThatAlreadyMatchesIsSkipped)
{
    Rig rig;
    preload(rig, storage_test::kEepromAcross,
            std::span{storage_test::kEepromData}.first(2));
    ASSERT_TRUE(rig.eeprom.writeIfDifferent(storage_test::kEepromAcross,
                                            storage_test::kEepromData));
    EXPECT_EQ(rig.bus.writes(),
              Frames{bytesOf(storage_test::kEepromSecondFrame)});
}

// uses-cert: stamp GOLD AE04-8432-FE75-F508
TEST(Eeprom24, WritesUpToTheEndOfTheWritableHalf)
{
    Rig rig;
    EXPECT_TRUE(rig.eeprom.writeIfDifferent(
        storage_test::kEepromLastWritable, storage_test::kEepromData));
}

// uses-cert: stamp GOLD 14EA-2F8E-E62A-2BA7
TEST(Eeprom24, RefusesTheProtectedHalfWithoutTraffic)
{
    Rig rig;
    for (const std::uint8_t address :
         {storage_test::kEepromStraddle, storage_test::kEepromProtected,
          storage_test::kEepromNearEnd}) {
        expectError(rig.eeprom.writeIfDifferent(address,
                                                storage_test::kEepromData),
                    PlatformError::BadArgument);
    }
    EXPECT_EQ(rig.bus.calls(), 0U);
}

// uses-cert: stamp GOLD 7D00-DB32-F7C4-69A6
TEST(Eeprom24, RefusesNoDataAndMoreThanTheDevice)
{
    Rig rig;
    const Bytes huge(storage::kEepromBytes + 1);
    expectError(rig.eeprom.writeIfDifferent(0, huge),
                PlatformError::BadArgument);
    expectError(rig.eeprom.writeIfDifferent(0, {}),
                PlatformError::BadArgument);
    EXPECT_EQ(rig.bus.calls(), 0U);
}

// uses-cert: stamp GOLD 38E9-3CC2-932E-80FB
TEST(Eeprom24, AFailedFirstReadWritesNothing)
{
    Rig rig;
    rig.bus.faults().reading = PlatformError::Nack;
    expectError(
        rig.eeprom.writeIfDifferent(0, storage_test::kEepromData),
        PlatformError::Nack);
    EXPECT_TRUE(rig.bus.writes().empty());
}

// uses-cert: stamp GOLD 1C1A-42BC-8E4F-8EF3
TEST(Eeprom24, AFailedWriteIsReportedWithoutPolling)
{
    Rig rig;
    rig.bus.faults().writing = PlatformError::Busy;
    expectError(
        rig.eeprom.writeIfDifferent(0, storage_test::kEepromData),
        PlatformError::Busy);
    EXPECT_EQ(rig.time.yields(), 0U);
}

// uses-cert: stamp GOLD 6401-5222-7C20-0E42
TEST(Eeprom24, YieldsWhileTheDeviceWrites)
{
    Rig rig;
    rig.bus.faults().busyPolls = storage_test::kEepromBusyPolls;
    ASSERT_TRUE(
        rig.eeprom.writeIfDifferent(0, storage_test::kEepromData));
    EXPECT_EQ(rig.time.yields(), storage_test::kEepromBusyPolls);
}

// uses-cert: stamp GOLD 9109-C23D-79F5-FE1F
TEST(Eeprom24, ADriverErrorWhilePollingMeansStillBusy)
{
    Rig rig;
    rig.bus.faults().busyPolls = storage_test::kEepromBusyPolls;
    rig.bus.faults().busyError = PlatformError::Driver;
    EXPECT_TRUE(
        rig.eeprom.writeIfDifferent(0, storage_test::kEepromData));
}

// uses-cert: stamp GOLD 4A89-CF92-9AC3-03ED
TEST(Eeprom24, AnotherPollingErrorIsReportedAtOnce)
{
    Rig rig;
    rig.bus.faults().busyPolls = 1;
    rig.bus.faults().busyError = PlatformError::NotPowered;
    expectError(
        rig.eeprom.writeIfDifferent(0, storage_test::kEepromData),
        PlatformError::NotPowered);
    EXPECT_EQ(rig.time.yields(), 0U);
}

// uses-cert: stamp GOLD E74D-92A2-2118-F970
TEST(Eeprom24, ADeviceThatNeverAnswersTimesOut)
{
    Rig rig;
    rig.bus.faults().busyPolls = storage_test::kEepromStuck;
    expectError(
        rig.eeprom.writeIfDifferent(0, storage_test::kEepromData),
        PlatformError::Timeout);
    EXPECT_EQ(rig.time.yields(),
              storage::kEepromWriteTimeoutMs / storage::kEepromAckPollMs);
}

// uses-cert: stamp GOLD 3A3C-C9EB-5DCE-92DA
TEST(Eeprom24, AReadBackThatDiffersFails)
{
    Rig rig;
    rig.bus.faults().forgetsWrites = true;
    expectError(
        rig.eeprom.writeIfDifferent(0, storage_test::kEepromData),
        PlatformError::Driver);
    EXPECT_EQ(rig.bus.writes().size(), 1U);
}
