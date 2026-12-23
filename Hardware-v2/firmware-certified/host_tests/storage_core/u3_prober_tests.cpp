// uses-cert: stamp-file GOLD A115-18EE-2169-11A8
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
// uses-cert: stamp GOLD BB31-E2A7-931F-7B3F
struct Rig {
    /// The flash, answering with the given ID.
    // uses-cert: stamp GOLD 7348-8C4C-6752-686E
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
// uses-cert: stamp GOLD 0627-906F-3ACC-412D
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
// uses-cert: stamp GOLD 9F19-80F4-64D8-DE07
void expectProbe(Rig& rig, ProbeStatus status)
{
    EXPECT_EQ(rig.prober.probe().status(), status);
}

// uses-cert: stamp GOLD 4FBD-C92E-31AB-37A1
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

// uses-cert: stamp GOLD 2132-006B-A966-C32A
TEST(U3Prober, ReportsAForeignIdAsReadAndSendsNothingMore)
{
    Rig rig{storage_test::kStrangerAnswer};
    expectProbe(rig, ProbeStatus::Read);
    EXPECT_EQ(rig.spi.frames().size(), storage_test::kLookFrames);
}

// uses-cert: stamp GOLD 92E2-D72D-A318-F58D
TEST(U3Prober, ReportsASilentBusAsRead)
{
    Rig rig{storage_test::kHighAnswer};
    const auto probe = rig.prober.probe();
    EXPECT_EQ(probe.status(), ProbeStatus::Read);
    EXPECT_EQ(probe.id(),
              storage::parseJedecId(storage_test::kHighAnswer));
}

// uses-cert: stamp GOLD 5150-8104-5750-05C1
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

// uses-cert: stamp GOLD F4AE-1CB7-83B0-2762
TEST(U3Prober, WaitsForAWriteThatIsStillRunning)
{
    Rig rig{storage_test::kGd25q128Answer};
    leaveErasing(rig, 2);
    expectProbe(rig, ProbeStatus::Read);
    EXPECT_GT(rig.time.yields(), 1U);
}

// uses-cert: stamp GOLD CB5A-7E35-AFD2-9902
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

// uses-cert: stamp GOLD CFF6-5C24-3A40-D574
TEST(U3Prober, ReportsAPartThatStaysBusy)
{
    Rig rig{storage_test::kGd25q128Answer};
    leaveErasing(rig, kForever);
    const auto probe = rig.prober.probe();
    EXPECT_EQ(probe.status(), ProbeStatus::Busy);
    EXPECT_TRUE(probe.id().has_value());
}

}  // namespace
