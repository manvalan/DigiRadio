// uses-cert: stamp-file GOLD 03CE-A7A3-0616-CA10
/// @file
/// Host tests of the write gate of U3 and of the lock of its pads.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <future>
#include <thread>
#include <utility>
#include <vector>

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

// uses-cert: stamp GOLD D2DA-2E25-00F8-F14F
TEST(U3PadLock, AWaiterGetsThePadsWhenTheyAreFreedInTime)
{
    U3PadLock lock;
    auto first = lock.acquire(kPadWait);
    ASSERT_TRUE(first);
    auto other = std::async(std::launch::async, [&] {
        return lock.acquire(kPadLongWait).has_value();
    });
    std::this_thread::sleep_for(core::toChrono(kPadHold));
    first.reset();
    EXPECT_TRUE(other.get());
}

// uses-cert: stamp GOLD CDF3-A326-37D4-B9D2
TEST(U3PadLock, GivesUpAtTheEndOfItsWaitAndNotBefore)
{
    U3PadLock lock;
    auto first = lock.acquire(kPadWait);
    ASSERT_TRUE(first);
    auto waited = std::async(std::launch::async, [&] {
        const auto start = std::chrono::steady_clock::now();
        static_cast<void>(lock.acquire(kPadWait));
        return std::chrono::steady_clock::now() - start;
    }).get();
    EXPECT_GE(waited, core::toChrono(kPadWait));
    EXPECT_LT(waited,
              core::toChrono(kPadWait) + core::toChrono(kPadWaitSlack));
}

/// Takes the pads turns times and counts, while it holds them, how many
/// users hold them too. The counts are plain: only the lock guards them.
// uses-cert: stamp GOLD 4250-165A-4D5F-7366
void competeForThePads(U3PadLock& lock, int& inside, int& most, int& turns)
{
    for (int turn = 0; turn < kPadTurns; ++turn) {
        const auto lease = lock.acquire(kPadLongWait);
        if (!lease) {
            continue;
        }
        ++inside;
        most = std::max(most, inside);
        ++turns;
        --inside;
    }
}

// uses-cert: stamp GOLD AFD4-377D-CC5B-6471
TEST(U3PadLock, KeepsOneUserAtATimeUnderContention)
{
    U3PadLock lock;
    int inside = 0;
    int most = 0;
    int turns = 0;
    std::vector<std::thread> users;
    for (int user = 0; user < kPadUsers; ++user) {
        users.emplace_back(
            [&] { competeForThePads(lock, inside, most, turns); });
    }
    for (auto& user : users) {
        user.join();
    }
    EXPECT_EQ(most, 1);
    EXPECT_EQ(turns, kPadUsers * kPadTurns);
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
