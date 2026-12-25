// uses-cert: stamp-file GOLD 1280-B2A7-FE25-4D1F
/// @file
/// Host tests of the hand-driven transport of U3 over a fake NOR flash, and
/// the scenario of the block device losing power mid-page and mid-erase.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

#include "../storage_core/fake_ota_state.hpp"
#include "bit_bang_flash_test_constants.hpp"
#include "fake_nor_pins.hpp"
#include "storage_shell/bit_bang_flash_constants.hpp"
#include "storage_shell/bit_bang_flash_io.hpp"
#include "storage_shell/u3_block_ops.hpp"

namespace {

using namespace storage;
using namespace storage_test;
using Bytes = core::Size<core::bytes>;
using platform::PlatformError;

/// Counts the beats.
// uses-cert: stamp GOLD 2826-023E-56A2-FD20
class CountingBeat final : public IHeartbeat {
public:
    /// Adds one.
    // uses-cert: stamp GOLD C40E-4A64-82A8-09B9
    void beat() override { ++beats; }

    /// Beats so far.
    int beats = 0;
};

/// A clock that moves only when the task gives the processor away.
// uses-cert: stamp GOLD B57E-2525-1BAB-D4E5
class SteppingTime final : public IYield, public core::IMonotonicClock {
public:
    /// Moves the clock on.
    // uses-cert: stamp GOLD 9E9E-C325-142E-0AC6
    void yieldFor(std::uint32_t /*ms*/) override
    {
        ++yields;
        nowMs += kYieldStepMs;
    }

    /// The time so far.
    // uses-cert: stamp GOLD 5D93-1033-3DA1-58ED
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{nowMs}};
    }

    /// Yields so far.
    int yields = 0;
    /// Milliseconds so far.
    std::int64_t nowMs = 0;
};

/// The transport over a fake part.
// uses-cert: stamp GOLD D9B8-27B6-11D7-047B
struct Rig {
    /// The part.
    FakeNorPins pins;
    /// The pad lock.
    U3PadLock lock;
    /// The heartbeat.
    CountingBeat beat;
    /// Clock and scheduler.
    SteppingTime time;
    /// The transport under test.
    storage_shell::BitBangFlashIo io{{pins, lock, beat, time, time}};
};

/// The address of a count of bytes.
// uses-cert: stamp GOLD 462F-B83A-29F5-160A
core::FlashOffset at(std::int64_t count)
{
    return core::FlashOffset{Bytes{count}};
}

/// The test page.
// uses-cert: stamp GOLD 6142-6BD7-644C-F9C2
PageAddress page()
{
    return PageAddress::make(at(kTestPage)).value();
}

/// The test sector.
// uses-cert: stamp GOLD 9F28-5E14-7F33-F700
SectorAddress sector()
{
    return SectorAddress::make(at(kTestSector)).value();
}

/// A page full of the test byte.
// uses-cert: stamp GOLD B4C0-EA2E-E554-C8F4
std::array<std::uint8_t, kPageBytes> fullPage()
{
    std::array<std::uint8_t, kPageBytes> data{};
    data.fill(kTestByte);
    return data;
}

// uses-cert: stamp GOLD 3DBE-B170-89BF-82B7
TEST(BitBangFlashIo, ProgramsAPageAndReadsItBack)
{
    Rig rig;
    rig.pins.chip.faults.busyReads = kBusyReads;
    const auto data = fullPage();
    EXPECT_TRUE(rig.io.program(page(), data));
    EXPECT_EQ(rig.pins.chip.memory[kTestPage], kTestByte);
    std::array<std::uint8_t, kPageBytes> seen{};
    EXPECT_TRUE(rig.io.read(page().address(), seen));
    EXPECT_EQ(seen, data);
    EXPECT_EQ(rig.time.yields, kBusyReads);
    EXPECT_EQ(rig.pins.claims, rig.pins.parks);
    EXPECT_EQ(rig.pins.chip.unknownFrames, 0);
}

// uses-cert: stamp GOLD FD57-9F11-C09D-455D
TEST(BitBangFlashIo, ErasesASectorAndBeats)
{
    Rig rig;
    const auto data = fullPage();
    ASSERT_TRUE(rig.io.program(page(), data));
    EXPECT_TRUE(rig.io.eraseSector(sector()));
    EXPECT_EQ(rig.pins.chip.memory[kTestPage], kErasedByte);
    EXPECT_GE(rig.beat.beats, 1);
}

// uses-cert: stamp GOLD E701-ADE5-6690-4EBD
TEST(BitBangFlashIo, FindsAPageCutByAPowerLoss)
{
    Rig rig;
    rig.pins.chip.faults.powerLossAfter = kHalfPage;
    EXPECT_EQ(rig.io.program(page(), fullPage()).error(),
              PlatformError::Driver);
}

// uses-cert: stamp GOLD DBDE-5023-F336-CEE6
TEST(BitBangFlashIo, FindsAnEraseCutByAPowerLoss)
{
    Rig rig;
    ASSERT_TRUE(rig.io.program(page(), fullPage()));
    rig.pins.chip.faults.eraseLossAfter = kHalfSector;
    rig.pins.chip.memory[kTestPage + kHalfSector] = kTestByte;
    EXPECT_EQ(rig.io.eraseSector(sector()).error(), PlatformError::Driver);
}

// uses-cert: stamp GOLD 8CA7-3384-2B9F-6660
TEST(BitBangFlashIo, GivesUpOnAPartThatStaysBusy)
{
    Rig rig;
    rig.pins.chip.faults.stuckBusy = true;
    EXPECT_EQ(rig.io.program(page(), fullPage()).error(),
              PlatformError::Timeout);
    EXPECT_EQ(rig.pins.claims, rig.pins.parks);
}

// uses-cert: stamp GOLD 6DF5-5A8B-3864-7DD4
TEST(BitBangFlashIo, StopsWhenWritingIsNotEnabled)
{
    Rig rig;
    rig.pins.chip.faults.ignoreWriteEnable = true;
    EXPECT_EQ(rig.io.program(page(), fullPage()).error(),
              PlatformError::WriteProtected);
    EXPECT_EQ(rig.pins.chip.memory[kTestPage], kErasedByte);
}

// uses-cert: stamp GOLD FB95-D342-15C7-5CAB
TEST(BitBangFlashIo, RefusesBadSizesWithoutTouchingThePads)
{
    Rig rig;
    const std::vector<std::uint8_t> tooLong(kPageBytes + 1, kTestByte);
    EXPECT_EQ(rig.io.program(page(), tooLong).error(),
              PlatformError::BadArgument);
    std::array<std::uint8_t, 2> past{};
    const auto last =
        U3Address::make(kU3FsRegion.end() - Bytes{1}).value();
    EXPECT_EQ(rig.io.read(last, past).error(), PlatformError::BadArgument);
    EXPECT_EQ(rig.pins.claims, 0);
}

// uses-cert: stamp GOLD 1ACC-3551-212D-0A5B
TEST(BitBangFlashIo, ReadsInFramesWithABeatEach)
{
    Rig rig;
    std::vector<std::uint8_t> out(kLongRead);
    EXPECT_TRUE(rig.io.read(page().address(), out));
    EXPECT_EQ(rig.beat.beats, kLongReadFrames);
}

// uses-cert: stamp GOLD DBE0-81AE-A7E7-DF0D
TEST(BitBangFlashIo, AnswersTheIdOfThePart)
{
    Rig rig;
    const auto id = rig.io.identity();
    ASSERT_TRUE(id);
    EXPECT_EQ(*id, (JedecId{kMakerGigaDevice, kTypeQ, kCapacity128Mbit}));
}

/// Runs call while another task holds the pads of the rig, and gives back
/// what it returned.
template <typename Call>
// uses-cert: stamp GOLD 9AB6-A27B-A0D4-2959
auto whileHeldElsewhere(Rig& rig, Call call)
{
    std::atomic<bool> held{false};
    std::atomic<bool> done{false};
    std::thread other{[&] {
        auto lease = rig.lock.acquire(kPlannedPadLeaseWait);
        held = true;
        while (!done) {
        }
    }};
    while (!held) {
    }
    const auto result = call();
    done = true;
    other.join();
    return result;
}

// uses-cert: stamp GOLD A4D5-9992-7D59-F0A1
TEST(BitBangFlashIo, WaitsForThePadsASecondAndNoMore)
{
    EXPECT_EQ(storage_shell::kPadLeaseWait, kPlannedPadLeaseWait);
    Rig rig;
    const auto waited = whileHeldElsewhere(rig, [&] {
        std::array<std::uint8_t, kPageBytes> seen{};
        const auto start = std::chrono::steady_clock::now();
        EXPECT_EQ(rig.io.read(page().address(), seen).error(),
                  PlatformError::Busy);
        return std::chrono::steady_clock::now() - start;
    });
    EXPECT_GE(waited, core::toChrono(kPlannedPadLeaseWait));
    EXPECT_LT(waited, core::toChrono(kPlannedPadLeaseWait) +
                          core::toChrono(kPadGiveUpSlack));
}

// uses-cert: stamp GOLD 1185-AD67-7A4A-9F7C
TEST(BitBangFlashIo, IsBusyWhileAnotherUserHoldsThePads)
{
    Rig rig;
    const int claims = whileHeldElsewhere(rig, [&] {
        std::array<std::uint8_t, kPageBytes> seen{};
        EXPECT_EQ(rig.io.identity().error(), PlatformError::Busy);
        EXPECT_EQ(rig.io.read(page().address(), seen).error(),
                  PlatformError::Busy);
        EXPECT_EQ(rig.io.program(page(), fullPage()).error(),
                  PlatformError::Busy);
        EXPECT_EQ(rig.io.eraseSector(sector()).error(),
                  PlatformError::Busy);
        return rig.pins.claims;
    });
    EXPECT_EQ(claims, 0);
}

/// The block operations of esp_littlefs over the transport and the part.
// uses-cert: stamp GOLD F96E-AE5C-AB22-B872
struct BlockRig {
    /// The ID that the part answers, as the boot probed it.
    // uses-cert: stamp GOLD 0105-B246-2822-52BD
    U3Probe probe() { return U3Probe::read(transport.io.identity().value()); }

    /// The transport over the fake part.
    Rig transport;
    /// No update runs.
    FakeOtaState ota;
    /// The write gate.
    FlashSession gate{transport.io, probe(), ota};
    /// The operations under test.
    storage_shell::U3BlockOps ops{transport.io, gate};
};

/// Two pages of the test byte.
// uses-cert: stamp GOLD 9955-1A4F-CBC0-D5FF
std::vector<std::uint8_t> twoPages()
{
    return std::vector<std::uint8_t>(kPageBytes + kPageBytes, kTestByte);
}

// uses-cert: stamp GOLD 3E4D-A963-C679-8D0D
TEST(U3BlockScenario, AWriteCutMidPageFailsAndIsWrittenAgainAfterAnErase)
{
    BlockRig rig;
    const auto data = twoPages();
    const auto address = static_cast<std::uint64_t>(kTestPage);
    rig.transport.pins.chip.faults.powerLossAfter = kHalfPage;
    EXPECT_EQ(rig.ops.write(address, data).error(), PlatformError::Driver);
    rig.transport.pins.chip.faults.powerLossAfter = -1;
    ASSERT_TRUE(rig.ops.erase(address, kSectorBytes));
    ASSERT_TRUE(rig.ops.write(address, data));
    std::vector<std::uint8_t> seen(data.size());
    ASSERT_TRUE(rig.ops.read(address, seen));
    EXPECT_EQ(seen, data);
}

// uses-cert: stamp GOLD AC33-3E6E-FD37-F699
TEST(U3BlockScenario, AnEraseCutMidSectorFailsAndIsEndedByAnotherErase)
{
    BlockRig rig;
    const auto address = static_cast<std::uint64_t>(kTestSector);
    // Past the cut, so the half erase leaves it behind.
    ASSERT_TRUE(rig.ops.write(address + kHalfSector, twoPages()));
    rig.transport.pins.chip.faults.eraseLossAfter = kHalfSector;
    EXPECT_EQ(rig.ops.erase(address, kSectorBytes).error(),
              PlatformError::Driver);
    rig.transport.pins.chip.faults.eraseLossAfter = -1;
    ASSERT_TRUE(rig.ops.erase(address, kSectorBytes));
    std::vector<std::uint8_t> seen(kSectorBytes);
    ASSERT_TRUE(rig.ops.read(address, seen));
    EXPECT_TRUE(std::ranges::all_of(
        seen, [](std::uint8_t byte) { return byte == kErasedByte; }));
}

}  // namespace
