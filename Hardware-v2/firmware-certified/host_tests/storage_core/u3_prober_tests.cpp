// uses-cert: stamp-file GOLD E636-21E4-B39E-693A
/// @file
/// Host tests of the bring-up and of the single probe of U3.

#include <cstdint>
#include <limits>

#include <gtest/gtest.h>

#include "fake_spi_nor.hpp"
#include "spi_nor_test_constants.hpp"
#include "storage/u3_prober.hpp"
#include "storage_test_constants.hpp"

namespace {

using storage::ProbeStatus;
using storage_test::FakeSpiNor;
using storage_test::Frame;

/// Status reads that outlast every timeout of the driver.
constexpr auto kForever = std::numeric_limits<std::uint32_t>::max();

/// A fake U3 and the prober over it.
// uses-cert: stamp GOLD 6C6A-CB48-8459-A1BB
struct Rig {
    /// The flash, answering with the given ID.
    // uses-cert: stamp GOLD F0D5-797C-FBC6-3A5D
    explicit Rig(std::array<std::uint8_t, storage::kJedecIdBytes> id)
        : spi{id, storage::kSectorBytes}
    {
    }

    FakeSpiNor spi;
    storage_test::FakeTime time;
    storage::SpiNorFlash flash{{.spi = spi, .yield = time, .clock = time}};
    storage::FlashBringUp bringUp{
        {.spi = spi, .yield = time, .clock = time}};
    storage::U3Prober prober{flash, bringUp};
};

/// Leaves an erase running for this many status reads, as after a reset
/// that cut one short.
// uses-cert: stamp GOLD 2184-DA66-D672-262B
void leaveErasing(Rig& rig, std::uint32_t reads)
{
    rig.spi.setBusyReads(reads);
    std::array<std::uint8_t, 1> one{};
    std::array<std::uint8_t, storage::kCommandBytes> four{};
    const std::array<std::uint8_t, 1> enable{storage::kOpWriteEnable};
    const std::array<std::uint8_t, storage::kCommandBytes> erase{
        storage::kOpSectorErase};
    EXPECT_TRUE(rig.spi.transfer(enable, one));
    EXPECT_TRUE(rig.spi.transfer(erase, four));
}

/// Expects the status and the ID of one probe.
// uses-cert: stamp GOLD 0970-71D8-EA44-A363
void expectProbe(Rig& rig, ProbeStatus status)
{
    EXPECT_EQ(rig.prober.probe().status(), status);
}

// uses-cert: stamp GOLD F2DB-AD4C-C2D5-6C9F
TEST(U3Prober, WakesThePartBeforeItReadsTheId)
{
    Rig rig{storage_test::kGd25q128Answer};
    const auto probe = rig.prober.probe();
    ASSERT_GE(rig.spi.frames().size(), storage_test::kLookFrames);
    EXPECT_EQ(rig.spi.frames()[0],
              (Frame{storage::kOpReleasePowerDown}));
    EXPECT_EQ(rig.spi.frames()[1].front(), storage::kOpReadStatus);
    EXPECT_EQ(rig.spi.frames()[2].front(), storage::kOpReadJedecId);
    EXPECT_GE(rig.time.nowMs(), storage::kReleaseWaitMs);
    EXPECT_EQ(probe.status(), ProbeStatus::Read);
    EXPECT_EQ(probe.id(),
              storage::parseJedecId(storage_test::kGd25q128Answer));
}

// uses-cert: stamp GOLD 904B-4FDE-BCE6-1451
TEST(U3Prober, ReportsAForeignIdAsReadAndSendsNothingMore)
{
    Rig rig{storage_test::kStrangerAnswer};
    expectProbe(rig, ProbeStatus::Read);
    EXPECT_EQ(rig.spi.frames().size(), storage_test::kLookFrames);
}

// uses-cert: stamp GOLD B4C6-0BA8-F6A9-5237
TEST(U3Prober, ReportsASilentBusAsRead)
{
    Rig rig{storage_test::kHighAnswer};
    const auto probe = rig.prober.probe();
    EXPECT_EQ(probe.status(), ProbeStatus::Read);
    EXPECT_EQ(probe.id(),
              storage::parseJedecId(storage_test::kHighAnswer));
}

// uses-cert: stamp GOLD ED60-8126-17A5-36AD
TEST(U3Prober, FailsWhenAnExchangeFails)
{
    for (const std::uint8_t opcode : {storage::kOpReleasePowerDown,
                                      storage::kOpReadJedecId,
                                      storage::kOpReadStatus}) {
        Rig rig{storage_test::kGd25q128Answer};
        rig.spi.failOn(opcode);
        const auto probe = rig.prober.probe();
        EXPECT_EQ(probe.status(), ProbeStatus::ReadFailed);
        EXPECT_FALSE(probe.id().has_value());
    }
}

// uses-cert: stamp GOLD 1796-5346-EACC-1BA2
TEST(U3Prober, WaitsForAWriteThatIsStillRunning)
{
    Rig rig{storage_test::kGd25q128Answer};
    leaveErasing(rig, 2);
    expectProbe(rig, ProbeStatus::Read);
    EXPECT_GT(rig.time.yields(), 1U);
}

// uses-cert: stamp GOLD 0C02-E600-8C02-9AA5
TEST(U3Prober, ReadsNoIdBeforeAWriteThatWasRunningHasEnded)
{
    Rig rig{storage_test::kGd25q128Answer};
    leaveErasing(rig, 2);
    const std::size_t before = rig.spi.frames().size();
    expectProbe(rig, ProbeStatus::Read);
    const auto& frames = rig.spi.frames();
    ASSERT_GT(frames.size(), before + storage_test::kSettleReads);
    for (std::size_t i = 0; i < storage_test::kSettleReads; ++i) {
        EXPECT_EQ(frames[before + 1 + i].front(), storage::kOpReadStatus);
    }
    EXPECT_EQ(frames[before + 1 + storage_test::kSettleReads].front(),
              storage::kOpReadJedecId);
}

// uses-cert: stamp GOLD DF96-F537-0FCB-C948
TEST(U3Prober, ReportsAPartThatStaysBusy)
{
    Rig rig{storage_test::kGd25q128Answer};
    leaveErasing(rig, kForever);
    const auto probe = rig.prober.probe();
    EXPECT_EQ(probe.status(), ProbeStatus::Busy);
    EXPECT_TRUE(probe.id().has_value());
}

}  // namespace
