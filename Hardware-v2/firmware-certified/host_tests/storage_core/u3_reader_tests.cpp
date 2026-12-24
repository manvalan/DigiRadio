// uses-cert: stamp-file GOLD CC0B-7319-A5B5-CD95
/// @file
/// Host tests of the read of U3 by hand, pin by pin.

#include <algorithm>
#include <concepts>
#include <numeric>
#include <span>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "fake_u3_bit_bang.hpp"
#include "storage/u3_read_constants.hpp"
#include "storage/u3_reader.hpp"
#include "u3_reader_test_constants.hpp"

namespace {

using core::PinLevel;
using storage::ProbeStatus;
using storage::U3ReadCommand;
using storage_test::FakeU3BitBang;
using Events = std::vector<std::string>;
using Reply = std::span<std::uint8_t>;
using ReadFrame = decltype(&storage::readU3Frame);

/// A read takes a command of the enum and no byte or number.
static_assert(std::invocable<ReadFrame, storage::IU3ReadPins&, U3ReadCommand,
                             Reply>);
static_assert(!std::invocable<ReadFrame, storage::IU3ReadPins&,
                              std::uint8_t, Reply>);
static_assert(!std::invocable<ReadFrame, storage::IU3ReadPins&, int, Reply>);

/// One read after the claim: status, gap, ID, pads let go.
const Events kOneRead{"claim",   "wait 50", "cs 0", "out 05", "in",
                      "cs 1",    "wait 5",  "cs 0", "out 9f", "in",
                      "in",      "in",      "cs 1", "park"};

/// Makes U3 answer this status and ID.
// uses-cert: stamp GOLD 0F9E-1CB7-0558-ECEE
void answer(FakeU3BitBang& pins, std::uint8_t status,
            const storage::JedecId& id)
{
    pins.replies = {status, id.manufacturer, id.type, id.capacity};
}

/// The look on a part that answers this.
// uses-cert: stamp GOLD EB25-4AD1-637B-D164
storage::U3Look lookAt(std::uint8_t status, const storage::JedecId& id)
{
    FakeU3BitBang pins;
    answer(pins, status, id);
    storage::U3BitBangReader reader{pins};
    return reader.look();
}

// uses-cert: stamp GOLD B178-39E8-3A33-07C9
TEST(U3Reader, ReadsStatusThenIdAndLetsThePadsGo)
{
    FakeU3BitBang pins;
    answer(pins, storage_test::kIdleStatus, storage_test::kBoardU3);
    storage::U3BitBangReader reader{pins};
    const auto id = reader.readId();
    ASSERT_TRUE(id);
    EXPECT_EQ(*id, storage_test::kBoardU3);
    EXPECT_EQ(pins.events, kOneRead);
}

// uses-cert: stamp GOLD A521-D5B8-F82E-EE9C
TEST(U3Reader, LetsThePadsGoAfterEveryRead)
{
    FakeU3BitBang pins;
    storage::U3BitBangReader reader{pins};
    static_cast<void>(reader.look());
    EXPECT_EQ(pins.events.back(), "park");
    pins.events.clear();
    static_cast<void>(reader.readId());
    static_cast<void>(reader.readId());
    EXPECT_EQ(std::ranges::count(pins.events, "park"), 2);
    EXPECT_EQ(pins.events.back(), "park");
}

// uses-cert: stamp GOLD FB2F-92F5-88BC-33DD
TEST(U3Reader, RestsWithCsHigh)
{
    FakeU3BitBang pins;
    storage::U3BitBangReader reader{pins};
    static_cast<void>(reader.look());
    const auto lastLow = std::ranges::find_last(pins.events, "cs 0");
    ASSERT_FALSE(lastLow.empty());
    EXPECT_TRUE(std::ranges::contains(lastLow, "cs 1"));
}

// uses-cert: stamp GOLD 011D-17A0-B86F-C71D
TEST(U3Reader, TheLookRunsTheRecoveryFirst)
{
    FakeU3BitBang pins;
    storage::U3BitBangReader reader{pins};
    static_cast<void>(reader.look());
    const auto release = std::ranges::find(pins.events, "out ab");
    const auto status = std::ranges::find(pins.events, "out 05");
    const auto id = std::ranges::find(pins.events, "out 9f");
    EXPECT_TRUE(release < status);
    EXPECT_TRUE(status < id);
    EXPECT_TRUE(id < pins.events.end());
}

// uses-cert: stamp GOLD 02B0-FBD0-CCEF-7BB3
TEST(U3Reader, AnyValueOfACommandStaysARead)
{
    FakeU3BitBang pins;
    std::uint8_t reply{};
    const auto forged =
        static_cast<U3ReadCommand>(storage_test::kWriteEnableValue);
    storage::readU3Frame(pins, forged, {&reply, 1});
    EXPECT_EQ(pins.events, (Events{"cs 0", "out 05", "in", "cs 1"}));
}

// uses-cert: stamp GOLD 243C-B63D-FB5D-6D0C
TEST(U3Reader, PassesAGoodPart)
{
    const auto look =
        lookAt(storage_test::kIdleStatus, storage_test::kBoardU3);
    EXPECT_TRUE(look.outcome);
    EXPECT_EQ(look.probe.status(), ProbeStatus::Read);
    EXPECT_EQ(look.identity.part, storage::FlashPart::Gd25q128);
    EXPECT_EQ(look.identity.readId, storage_test::kBoardU3);
    ASSERT_TRUE(look.idle);
    EXPECT_EQ(look.idle->pulledUp, PinLevel::High);
}

// uses-cert: stamp GOLD 2D2D-9B40-BAB3-08F7
TEST(U3Reader, ASilentPartKeepsItsBytesAndNoPart)
{
    const storage::JedecId silent{storage_test::kSilentLow,
                                  storage_test::kSilentLow,
                                  storage_test::kSilentLow};
    const auto look = lookAt(storage_test::kSilentLow, silent);
    EXPECT_FALSE(look.outcome);
    EXPECT_EQ(look.identity.readId, silent);
    EXPECT_FALSE(look.identity.part);
}

// uses-cert: stamp GOLD DD2C-F202-AAB5-B18E
TEST(U3Reader, APartOfAnotherPlaceIsRefused)
{
    const auto look =
        lookAt(storage_test::kIdleStatus, storage_test::kBoardU7);
    EXPECT_FALSE(look.outcome);
    EXPECT_FALSE(look.identity.part);
}

// uses-cert: stamp GOLD 2F32-046A-156F-7AE1
TEST(U3Reader, ABusyPartIsNotAccepted)
{
    const auto look =
        lookAt(storage_test::kBusyStatus, storage_test::kBoardU3);
    EXPECT_FALSE(look.outcome);
    EXPECT_EQ(look.probe.status(), ProbeStatus::Busy);
}

// uses-cert: stamp GOLD F422-7CB9-97FB-D52B
TEST(U3Reader, PadsThatCannotBeClaimedReadNothing)
{
    FakeU3BitBang pins;
    pins.claimResult = std::unexpected{platform::PlatformError::Driver};
    storage::U3BitBangReader reader{pins};
    const storage::U3Look look = reader.look();
    ASSERT_FALSE(look.outcome);
    EXPECT_EQ(look.outcome.error(), platform::PlatformError::NotPowered);
    EXPECT_FALSE(reader.readId());
    EXPECT_EQ(pins.events, (Events{"claim", "park", "claim", "park"}));
}

/// Microseconds of one "wait N" step; nothing for the other steps.
// uses-cert: stamp GOLD 8597-22CB-3D02-366C
std::int64_t waitOf(const std::string& event)
{
    const std::string word{"wait "};
    return event.starts_with(word) ? std::stoll(event.substr(word.size()))
                                   : 0;
}

// uses-cert: stamp GOLD 1C6F-8327-6C8F-0EB1
TEST(U3Reader, OneReadStaysInsideItsTimeBudget)
{
    FakeU3BitBang pins;
    storage::U3BitBangReader reader{pins};
    static_cast<void>(reader.readId());
    const auto wireBytes = std::ranges::count_if(
        pins.events, [](const std::string& event) {
            return event == "in" || event.starts_with("out ");
        });
    EXPECT_EQ(static_cast<std::size_t>(wireBytes), storage::kReadWireBytes);
    std::int64_t waited = 0;
    for (const std::string& event : pins.events) {
        waited += waitOf(event);
    }
    const std::int64_t clocked = wireBytes *
                                 storage::kHalfPeriodsPerByte *
                                 storage::kBitBangHalfPeriod.value();
    EXPECT_EQ(waited + clocked, storage::kReadWaitTotal.value());
    EXPECT_LT(waited + clocked, storage::kReadTimeLimit.value());
}

}  // namespace
