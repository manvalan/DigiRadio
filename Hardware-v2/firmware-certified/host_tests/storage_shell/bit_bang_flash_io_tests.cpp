// uses-cert: stamp-file GOLD 2FC2-9D0B-BE81-6A6D
/// @file
/// Host tests of the hand-driven transport of U3 over a fake NOR flash.

#include <gtest/gtest.h>

#include <array>
#include <atomic>
#include <thread>
#include <vector>

#include "bit_bang_flash_test_constants.hpp"
#include "fake_nor_pins.hpp"
#include "storage_shell/bit_bang_flash_io.hpp"

namespace {

using namespace storage;
using namespace storage_test;
using Bytes = core::Size<core::bytes>;
using platform::PlatformError;

/// Counts the beats.
// uses-cert: stamp GOLD 3B1A-DA0D-D873-F5A9
class CountingBeat final : public IHeartbeat {
public:
    /// Adds one.
    // uses-cert: stamp GOLD 3BE9-C640-D81D-89D3
    void beat() override { ++beats; }

    /// Beats so far.
    int beats = 0;
};

/// A clock that moves only when the task gives the processor away.
// uses-cert: stamp GOLD A946-AE36-A445-F94E
class SteppingTime final : public IYield, public core::IMonotonicClock {
public:
    /// Moves the clock on.
    // uses-cert: stamp GOLD 7970-C7D6-C7F0-A07B
    void yieldFor(std::uint32_t /*ms*/) override
    {
        ++yields;
        nowMs += kYieldStepMs;
    }

    /// The time so far.
    // uses-cert: stamp GOLD 046A-4416-CCB4-D366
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
// uses-cert: stamp GOLD EBE6-38B3-FB95-D11E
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
// uses-cert: stamp GOLD 5D75-1A10-6D3D-7B54
core::FlashOffset at(std::int64_t count)
{
    return core::FlashOffset{Bytes{count}};
}

/// The test page.
// uses-cert: stamp GOLD 35F4-DF65-D18E-E80A
PageAddress page()
{
    return PageAddress::make(at(kTestPage)).value();
}

/// The test sector.
// uses-cert: stamp GOLD 3A7D-7692-4850-B297
SectorAddress sector()
{
    return SectorAddress::make(at(kTestSector)).value();
}

/// A page full of the test byte.
// uses-cert: stamp GOLD 23D3-AC34-65B2-0B4A
std::array<std::uint8_t, kPageBytes> fullPage()
{
    std::array<std::uint8_t, kPageBytes> data{};
    data.fill(kTestByte);
    return data;
}

// uses-cert: stamp GOLD EA88-5311-E60B-E149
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

// uses-cert: stamp GOLD EFF8-2EF9-057A-E982
TEST(BitBangFlashIo, ErasesASectorAndBeats)
{
    Rig rig;
    const auto data = fullPage();
    ASSERT_TRUE(rig.io.program(page(), data));
    EXPECT_TRUE(rig.io.eraseSector(sector()));
    EXPECT_EQ(rig.pins.chip.memory[kTestPage], kErasedByte);
    EXPECT_GE(rig.beat.beats, 1);
}

// uses-cert: stamp GOLD 0AF1-A338-ADD0-4B9F
TEST(BitBangFlashIo, FindsAPageCutByAPowerLoss)
{
    Rig rig;
    rig.pins.chip.faults.powerLossAfter = kHalfPage;
    EXPECT_EQ(rig.io.program(page(), fullPage()).error(),
              PlatformError::Driver);
}

// uses-cert: stamp GOLD D097-2AF3-8CFB-F997
TEST(BitBangFlashIo, FindsAnEraseCutByAPowerLoss)
{
    Rig rig;
    ASSERT_TRUE(rig.io.program(page(), fullPage()));
    rig.pins.chip.faults.eraseLossAfter = kHalfSector;
    rig.pins.chip.memory[kTestPage + kHalfSector] = kTestByte;
    EXPECT_EQ(rig.io.eraseSector(sector()).error(), PlatformError::Driver);
}

// uses-cert: stamp GOLD 0168-1435-CD21-6D01
TEST(BitBangFlashIo, GivesUpOnAPartThatStaysBusy)
{
    Rig rig;
    rig.pins.chip.faults.stuckBusy = true;
    EXPECT_EQ(rig.io.program(page(), fullPage()).error(),
              PlatformError::Timeout);
    EXPECT_EQ(rig.pins.claims, rig.pins.parks);
}

// uses-cert: stamp GOLD FD60-6A3C-C4BA-2A50
TEST(BitBangFlashIo, StopsWhenWritingIsNotEnabled)
{
    Rig rig;
    rig.pins.chip.faults.ignoreWriteEnable = true;
    EXPECT_EQ(rig.io.program(page(), fullPage()).error(),
              PlatformError::WriteProtected);
    EXPECT_EQ(rig.pins.chip.memory[kTestPage], kErasedByte);
}

// uses-cert: stamp GOLD D163-9261-5B82-54DD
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

// uses-cert: stamp GOLD 596C-80CA-EFDC-C1CB
TEST(BitBangFlashIo, ReadsInFramesWithABeatEach)
{
    Rig rig;
    std::vector<std::uint8_t> out(kLongRead);
    EXPECT_TRUE(rig.io.read(page().address(), out));
    EXPECT_EQ(rig.beat.beats, kLongReadFrames);
}

// uses-cert: stamp GOLD E5E9-BCBF-E99E-7BE0
TEST(BitBangFlashIo, AnswersTheIdOfThePart)
{
    Rig rig;
    const auto id = rig.io.identity();
    ASSERT_TRUE(id);
    EXPECT_EQ(*id, (JedecId{kMakerGigaDevice, kTypeQ, kCapacity128Mbit}));
}

// uses-cert: stamp GOLD 6964-3235-D855-D922
TEST(BitBangFlashIo, IsBusyWhileAnotherUserHoldsThePads)
{
    Rig rig;
    std::atomic<bool> held{false};
    std::atomic<bool> done{false};
    std::thread other{[&] {
        auto lease = rig.lock.acquire(core::Delay<core::ms>{1});
        held = true;
        while (!done) {
        }
    }};
    while (!held) {
    }
    EXPECT_EQ(rig.io.identity().error(), PlatformError::Busy);
    done = true;
    other.join();
}

}  // namespace
