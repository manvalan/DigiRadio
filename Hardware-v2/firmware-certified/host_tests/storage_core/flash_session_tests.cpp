// uses-cert: stamp-file GOLD C10C-A040-F83C-CE41
/// @file
/// Host tests of the write gate of U3 and of the lock of its pads.

#include <gtest/gtest.h>

#include <array>
#include <future>
#include <utility>

#include "fake_flash_io.hpp"
#include "fake_ota_state.hpp"
#include "flash_session_test_constants.hpp"
#include "storage/flash_session.hpp"
#include "storage/u3_pad_lock.hpp"

namespace {

using namespace storage;
using namespace storage_test;

/// The ID of the part of the boards.
// uses-cert: stamp GOLD 42B9-A888-9422-DC84
JedecId gd25q128()
{
    return {kMakerGigaDevice, kTypeQ, kCapacity128Mbit};
}

/// A gate over a fake transport, probed at boot with the given result.
// uses-cert: stamp GOLD 122E-EC48-FB4D-DD9B
struct Rig {
    /// The transport.
    FakeFlashIo io;
    /// The update state.
    FakeOtaState ota;
    /// The gate under test.
    FlashSession gate;

    /// Probed at boot with probe.
    // uses-cert: stamp GOLD AA84-EAF2-AB57-C1DE
    explicit Rig(const U3Probe& probe) : gate{io, probe, ota} {}
};

// uses-cert: stamp GOLD C18A-E073-4C80-A5D3
TEST(FlashSession, OpensForTheProbedPart)
{
    Rig rig{U3Probe::read(gd25q128())};
    auto session = rig.gate.open();
    ASSERT_TRUE(session);
    const std::array data{kSessionByte};
    const auto page =
        PageAddress::make(core::FlashOffset{core::Size<core::bytes>{
                              kSessionPage}})
            .value();
    EXPECT_TRUE(session->program(page, data));
    EXPECT_EQ(rig.io.bytes[kSessionPage], kSessionByte);
}

// uses-cert: stamp GOLD 6631-1557-DC79-8B4A
TEST(FlashSession, RefusesDuringAnUpdate)
{
    Rig rig{U3Probe::read(gd25q128())};
    rig.ota.running = true;
    EXPECT_EQ(rig.gate.open().error(), FlashRefusal::OtaRunning);
    EXPECT_EQ(rig.io.counts.identityReads, 0);
}

// uses-cert: stamp GOLD EE2C-8C97-E8BC-3249
TEST(FlashSession, RefusesWithoutAProbedId)
{
    Rig rig{U3Probe::failed()};
    EXPECT_EQ(rig.gate.open().error(), FlashRefusal::NotProbed);
}

// uses-cert: stamp GOLD 5079-585D-F6E7-D08A
TEST(FlashSession, RefusesWhenTheIdCannotBeRead)
{
    Rig rig{U3Probe::read(gd25q128())};
    rig.io.results.identity = std::unexpected{platform::PlatformError::Nack};
    EXPECT_EQ(rig.gate.open().error(), FlashRefusal::ReadFailed);
}

// uses-cert: stamp GOLD 0760-FABA-A8A0-D00D
TEST(FlashSession, RefusesAnotherPart)
{
    Rig rig{U3Probe::read(gd25q128())};
    rig.io.results.identity =
        JedecId{kMakerWinbond, kTypeQ, kCapacity128Mbit};
    EXPECT_EQ(rig.gate.open().error(), FlashRefusal::IdentityChanged);
}

// uses-cert: stamp GOLD F170-471F-5C62-4D46
TEST(U3PadLock, GivesThePadsToOneUserAtATime)
{
    U3PadLock lock;
    auto first = lock.acquire(kPadWait);
    ASSERT_TRUE(first);
    auto other = std::async(std::launch::async,
                            [&] { return lock.acquire(kPadWait); });
    EXPECT_FALSE(other.get());
}

// uses-cert: stamp GOLD 2762-5BE4-DC0A-0E33
TEST(U3PadLock, FreesThePadsOnceWhenTheLeaseMoves)
{
    U3PadLock lock;
    {
        auto lease = lock.acquire(kPadWait);
        ASSERT_TRUE(lease);
        PadLease moved{std::move(*lease)};
    }
    EXPECT_TRUE(lock.acquire(kPadWait));
}

}  // namespace
