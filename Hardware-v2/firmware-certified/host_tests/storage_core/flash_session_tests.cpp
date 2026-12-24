// uses-cert: stamp-file GOLD 8D81-D492-2A34-0E94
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
// uses-cert: stamp GOLD 5ED5-6EC5-A718-0D2F
JedecId gd25q128()
{
    return {kMakerGigaDevice, kTypeQ, kCapacity128Mbit};
}

/// A gate over a fake transport, probed at boot with the given result.
// uses-cert: stamp GOLD 5E63-F1DC-169B-65B0
struct Rig {
    /// The transport.
    FakeFlashIo io;
    /// The update state.
    FakeOtaState ota;
    /// The gate under test.
    FlashSession gate;

    /// Probed at boot with probe.
    // uses-cert: stamp GOLD 090C-4EED-EACA-5CD4
    explicit Rig(const U3Probe& probe) : gate{io, probe, ota} {}
};

// uses-cert: stamp GOLD 9B5B-F6FF-F405-A5D3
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

// uses-cert: stamp GOLD 635B-18A2-BD80-CDB7
TEST(FlashSession, RefusesDuringAnUpdate)
{
    Rig rig{U3Probe::read(gd25q128())};
    rig.ota.running = true;
    EXPECT_EQ(rig.gate.open().error(), FlashRefusal::OtaRunning);
    EXPECT_EQ(rig.io.counts.identityReads, 0);
}

// uses-cert: stamp GOLD 9A33-63BB-1C8F-EB19
TEST(FlashSession, RefusesWithoutAProbedId)
{
    Rig rig{U3Probe::failed()};
    EXPECT_EQ(rig.gate.open().error(), FlashRefusal::NotProbed);
}

// uses-cert: stamp GOLD AB56-6B21-0BEF-C125
TEST(FlashSession, RefusesWhenTheIdCannotBeRead)
{
    Rig rig{U3Probe::read(gd25q128())};
    rig.io.results.identity = std::unexpected{platform::PlatformError::Nack};
    EXPECT_EQ(rig.gate.open().error(), FlashRefusal::ReadFailed);
}

// uses-cert: stamp GOLD 43E2-D44B-835F-2509
TEST(FlashSession, RefusesAnotherPart)
{
    Rig rig{U3Probe::read(gd25q128())};
    rig.io.results.identity =
        JedecId{kMakerWinbond, kTypeQ, kCapacity128Mbit};
    EXPECT_EQ(rig.gate.open().error(), FlashRefusal::IdentityChanged);
}

// uses-cert: stamp GOLD FACF-5BB8-3947-E44C
TEST(U3PadLock, GivesThePadsToOneUserAtATime)
{
    U3PadLock lock;
    auto first = lock.acquire(kPadWait);
    ASSERT_TRUE(first);
    auto other = std::async(std::launch::async,
                            [&] { return lock.acquire(kPadWait); });
    EXPECT_FALSE(other.get());
}

// uses-cert: stamp GOLD D9B2-3130-6BD1-A056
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
