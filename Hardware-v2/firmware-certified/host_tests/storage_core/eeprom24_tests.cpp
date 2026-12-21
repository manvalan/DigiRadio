// uses-cert: stamp-file GOLD C7DA-49DD-0FBF-6ED4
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
// uses-cert: stamp GOLD D7F1-1EE6-A72E-80FE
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
// uses-cert: stamp GOLD 215E-145D-F776-AA13
void expectError(const Result& result, PlatformError error)
{
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), error);
}

/// Bytes of a frame or range.
// uses-cert: stamp GOLD 5A08-A91F-0609-EAD5
Bytes bytesOf(std::span<const std::uint8_t> raw)
{
    return {raw.begin(), raw.end()};
}

/// Puts the bytes into the memory of the device.
// uses-cert: stamp GOLD F49E-400B-6CC0-20D5
void preload(Rig& rig, std::uint8_t address,
             std::span<const std::uint8_t> bytes)
{
    std::ranges::copy(bytes, rig.bus.memory().begin() + address);
}

}  // namespace

// uses-cert: stamp GOLD FF6C-EF55-A2FC-DB2E
TEST(Eeprom24ChangedPages, IsEmptyForEqualBytes)
{
    EXPECT_TRUE(changedPages(storage_test::kEepromData,
                             storage_test::kEepromData,
                             storage_test::kEepromAcross)
                    .none());
}

// uses-cert: stamp GOLD DEFF-E056-0BD1-47D8
TEST(Eeprom24ChangedPages, MarksOnlyThePageOfADifferentByte)
{
    const auto changed = changedPages(storage_test::kEepromData,
                                      storage_test::kEepromOneOff,
                                      storage_test::kEepromInPage);
    EXPECT_EQ(changed.count(), 1U);
    EXPECT_TRUE(changed.test(storage_test::kEepromInPageNumber));
}

// uses-cert: stamp GOLD 50F2-BB7F-48CD-9ECD
TEST(Eeprom24ChangedPages, MarksBothPagesOfARangeThatCrosses)
{
    const auto changed = changedPages(storage_test::kEepromBlank,
                                      storage_test::kEepromData,
                                      storage_test::kEepromAcross);
    EXPECT_EQ(changed.count(), 2U);
    EXPECT_TRUE(changed.test(1));
    EXPECT_TRUE(changed.test(2));
}

// uses-cert: stamp GOLD EE9B-BC1C-62C0-0E21
TEST(Eeprom24, ReadsFromTheWordAddress)
{
    Rig rig;
    preload(rig, storage_test::kEepromInPage, storage_test::kEepromData);
    Bytes out(storage_test::kEepromData.size());
    ASSERT_TRUE(rig.eeprom.read(storage_test::kEepromInPage, out));
    EXPECT_EQ(out, bytesOf(storage_test::kEepromData));
}

// uses-cert: stamp GOLD ED1B-E35F-EC79-DD99
TEST(Eeprom24, AShortReadFails)
{
    Rig rig;
    rig.bus.faults().shortBy = 1;
    Bytes out(2);
    expectError(rig.eeprom.read(0, out), PlatformError::Driver);
}

// uses-cert: stamp GOLD 43A8-AE4C-8A61-79AE
TEST(Eeprom24, ABusErrorInReadIsReported)
{
    Rig rig;
    rig.bus.faults().reading = PlatformError::Nack;
    Bytes out(1);
    expectError(rig.eeprom.read(0, out), PlatformError::Nack);
}

// uses-cert: stamp GOLD 9814-3E67-D65E-4DF3
TEST(Eeprom24, RefusesAReadOfNothingOrBeyondTheDevice)
{
    Rig rig;
    Bytes out(storage_test::kEepromData.size());
    expectError(rig.eeprom.read(storage_test::kEepromNearEnd, out),
                PlatformError::BadArgument);
    expectError(rig.eeprom.read(0, {}), PlatformError::BadArgument);
    EXPECT_EQ(rig.bus.calls(), 0U);
}

// uses-cert: stamp GOLD 044F-EF75-2E5D-2868
TEST(Eeprom24, ReadsTheEui64)
{
    Rig rig;
    preload(rig, storage::kEepromEuiAddress, storage_test::kEui);
    const auto eui = rig.eeprom.readEui64();
    ASSERT_TRUE(eui.has_value());
    EXPECT_TRUE(std::ranges::equal(eui->bytes(), storage_test::kEui));
}

// uses-cert: stamp GOLD 9C48-B653-5A63-821D
TEST(Eeprom24, ABlankEui64Fails)
{
    Rig rig;
    preload(rig, storage::kEepromEuiAddress, storage_test::kEuiHigh);
    expectError(rig.eeprom.readEui64(), PlatformError::BadArgument);
}

// uses-cert: stamp GOLD 1988-1A55-244E-8A06
TEST(Eeprom24, AFailedEui64ReadKeepsItsError)
{
    Rig rig;
    rig.bus.faults().reading = PlatformError::Timeout;
    expectError(rig.eeprom.readEui64(), PlatformError::Timeout);
}

// uses-cert: stamp GOLD CCC6-C710-142D-ECFD
TEST(Eeprom24, IdenticalDataIsNotWritten)
{
    Rig rig;
    preload(rig, storage_test::kEepromAcross, storage_test::kEepromData);
    ASSERT_TRUE(rig.eeprom.writeIfDifferent(storage_test::kEepromAcross,
                                            storage_test::kEepromData));
    EXPECT_TRUE(rig.bus.writes().empty());
    EXPECT_EQ(rig.bus.calls(), 1U);
}

// uses-cert: stamp GOLD 3341-C90C-970F-8AFD
TEST(Eeprom24, OneDifferentByteWritesOnePage)
{
    Rig rig;
    preload(rig, storage_test::kEepromInPage, storage_test::kEepromData);
    ASSERT_TRUE(rig.eeprom.writeIfDifferent(storage_test::kEepromInPage,
                                            storage_test::kEepromOneOff));
    EXPECT_EQ(rig.bus.writes(),
              Frames{bytesOf(storage_test::kEepromOneOffFrame)});
}

// uses-cert: stamp GOLD 5B4A-18EF-70D6-80E4
TEST(Eeprom24, ARangeOverTwoPagesWritesEachOfThem)
{
    Rig rig;
    ASSERT_TRUE(rig.eeprom.writeIfDifferent(storage_test::kEepromAcross,
                                            storage_test::kEepromData));
    const Frames expected{bytesOf(storage_test::kEepromFirstFrame),
                          bytesOf(storage_test::kEepromSecondFrame)};
    EXPECT_EQ(rig.bus.writes(), expected);
}

// uses-cert: stamp GOLD 8F05-4A7A-6CFC-DC34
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

// uses-cert: stamp GOLD CE12-136A-0E9B-CC03
TEST(Eeprom24, WritesUpToTheEndOfTheWritableHalf)
{
    Rig rig;
    EXPECT_TRUE(rig.eeprom.writeIfDifferent(
        storage_test::kEepromLastWritable, storage_test::kEepromData));
}

// uses-cert: stamp GOLD 6A52-BD7F-4EE1-0B08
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

// uses-cert: stamp GOLD 1FB3-86A2-AD3F-891D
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

// uses-cert: stamp GOLD 9225-D219-B0B3-CC57
TEST(Eeprom24, AFailedFirstReadWritesNothing)
{
    Rig rig;
    rig.bus.faults().reading = PlatformError::Nack;
    expectError(
        rig.eeprom.writeIfDifferent(0, storage_test::kEepromData),
        PlatformError::Nack);
    EXPECT_TRUE(rig.bus.writes().empty());
}

// uses-cert: stamp GOLD CDC0-D129-FC60-59B2
TEST(Eeprom24, AFailedWriteIsReportedWithoutPolling)
{
    Rig rig;
    rig.bus.faults().writing = PlatformError::Busy;
    expectError(
        rig.eeprom.writeIfDifferent(0, storage_test::kEepromData),
        PlatformError::Busy);
    EXPECT_EQ(rig.time.yields(), 0U);
}

// uses-cert: stamp GOLD 105D-0BA9-1873-71E3
TEST(Eeprom24, YieldsWhileTheDeviceWrites)
{
    Rig rig;
    rig.bus.faults().busyPolls = storage_test::kEepromBusyPolls;
    ASSERT_TRUE(
        rig.eeprom.writeIfDifferent(0, storage_test::kEepromData));
    EXPECT_EQ(rig.time.yields(), storage_test::kEepromBusyPolls);
}

// uses-cert: stamp GOLD 0F83-5C86-D62A-0895
TEST(Eeprom24, ADriverErrorWhilePollingMeansStillBusy)
{
    Rig rig;
    rig.bus.faults().busyPolls = storage_test::kEepromBusyPolls;
    rig.bus.faults().busyError = PlatformError::Driver;
    EXPECT_TRUE(
        rig.eeprom.writeIfDifferent(0, storage_test::kEepromData));
}

// uses-cert: stamp GOLD 8D53-7829-F95D-0C6D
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

// uses-cert: stamp GOLD 26C4-C9A1-8745-35E5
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

// uses-cert: stamp GOLD 1D25-6C21-E403-86A3
TEST(Eeprom24, AReadBackThatDiffersFails)
{
    Rig rig;
    rig.bus.faults().forgetsWrites = true;
    expectError(
        rig.eeprom.writeIfDifferent(0, storage_test::kEepromData),
        PlatformError::Driver);
    EXPECT_EQ(rig.bus.writes().size(), 1U);
}
