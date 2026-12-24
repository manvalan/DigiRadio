// uses-cert: stamp-file GOLD 8F84-F905-AEB6-82BB
/// @file
/// Host tests of the check of the flash U3.

#include <expected>
#include <optional>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "diag_board/flash_u3_check.hpp"
#include "diag_board_test_constants.hpp"
#include "expect_reading.hpp"

namespace {

using diag::FlashU3Check;
using diag::Outcome;
using diag_test::expectReading;
using platform::PlatformError;
using storage::FlashPart;

/// Uptime of the identification.
constexpr core::Instant<core::ms> kAt{diag_test::kFirstReadAt};

/// The identity of an accepted part.
// uses-cert: stamp GOLD E108-2BF4-D9DD-804A
storage::FlashIdentity accepted(FlashPart part, storage::JedecId id)
{
    return {.part = part, .readId = id};
}

/// The identity of an answer that was not accepted.
// uses-cert: stamp GOLD BA18-F0AF-0E25-BD73
storage::FlashIdentity refused(storage::JedecId id)
{
    return {.part = std::nullopt, .readId = id};
}

/// Tells a new check of one identification and expects its reading.
// uses-cert: stamp GOLD 5B8D-225C-2AFA-5885
void expectVerdict(const platform::PlatformStatus& outcome,
                   const storage::FlashIdentity& identity, Outcome expected,
                   std::string_view detail)
{
    FlashU3Check check;
    check.onIdentify(outcome, identity, kAt);
    expectReading(check, expected, detail);
    EXPECT_EQ(check.read().takenAtMs, diag_test::kFirstReadMs);
}

/// A refused answer, as identify() reports it.
const platform::PlatformStatus kRefused =
    std::unexpected(PlatformError::BadArgument);

}  // namespace

// uses-cert: stamp GOLD EB3E-AB9E-9127-B774
TEST(FlashU3Check, IsNotReadBeforeAnIdentify)
{
    const FlashU3Check check;
    expectReading(check, Outcome::NotRun, "not_read");
}

// uses-cert: stamp GOLD C2FE-8FAA-7C95-14D3
TEST(FlashU3Check, PassesForBothAcceptedParts)
{
    expectVerdict({}, accepted(FlashPart::Gd25q128, diag_test::kGd25q128Id),
                  Outcome::Passed, "ok C84018");
    expectVerdict({},
                  accepted(FlashPart::W25q128jv, diag_test::kW25q128jvId),
                  Outcome::Passed, "ok EF4018");
}

// uses-cert: stamp GOLD 7E1D-F078-A6E2-F61D
TEST(FlashU3Check, FailsWhenNothingAnswers)
{
    for (const auto id : {diag_test::kHighId, diag_test::kLowId}) {
        expectVerdict(std::unexpected(PlatformError::Nack), refused(id),
                      Outcome::Failed,
                      id == diag_test::kHighId ? "absent ff ff ff"
                                               : "absent 00 00 00");
    }
}

// uses-cert: stamp GOLD 6C9A-2B14-B204-DCA5
TEST(FlashU3Check, ShowsTheDoSampleOfAnAbsentFlash)
{
    FlashU3Check check;
    check.noteIdleSample({core::PinLevel::Low, core::PinLevel::High});
    check.onIdentify(std::unexpected(PlatformError::Nack),
                     refused(diag_test::kHighId), kAt);
    expectReading(check, Outcome::Failed, "absent ff ff ff do=0/1");
    check.noteIdleSample({core::PinLevel::High, core::PinLevel::Low});
    check.onIdentify(std::unexpected(PlatformError::Nack),
                     refused(diag_test::kLowId), kAt);
    expectReading(check, Outcome::Failed, "absent 00 00 00 do=1/0");
}

// uses-cert: stamp GOLD F688-3E3B-F5A3-D263
TEST(FlashU3Check, LeavesTheSampleOutOfAPass)
{
    FlashU3Check check;
    check.noteIdleSample({core::PinLevel::Low, core::PinLevel::High});
    check.onIdentify(
        {}, accepted(FlashPart::Gd25q128, diag_test::kGd25q128Id), kAt);
    expectReading(check, Outcome::Passed, "ok C84018");
}

// uses-cert: stamp GOLD AFCD-A5BC-AA7E-4E8E
TEST(FlashU3Check, FailsForAPartThatIsNotU3)
{
    expectVerdict(kRefused, refused(diag_test::kW25q16jwId), Outcome::Failed,
                  "wrong_part EF6015");
    expectVerdict(kRefused, refused(diag_test::kStrangerId), Outcome::Failed,
                  "unknown_part C22018");
}

// uses-cert: stamp GOLD E348-290E-9860-9BD4
TEST(FlashU3Check, NeverPassesAPartAcceptedForAnotherSocket)
{
    expectVerdict({}, accepted(FlashPart::W25q16jw, diag_test::kW25q16jwId),
                  Outcome::Failed, "wrong_part EF6015");
}

// uses-cert: stamp GOLD 798D-49FF-270E-971E
TEST(FlashU3Check, FailsWithoutAnId)
{
    const storage::FlashIdentity none{};
    expectVerdict(std::unexpected(PlatformError::Driver), none,
                  Outcome::Failed, "spi_error");
    expectVerdict({}, none, Outcome::Failed, "spi_error");
    expectVerdict(std::unexpected(PlatformError::NotPowered), none,
                  Outcome::Failed, "bus_unavailable");
}

// uses-cert: stamp GOLD 84C9-9E72-05B7-B317
TEST(FlashU3Check, FailsAnAcceptedIdThatTheDriverDoesNotHold)
{
    const auto identity = refused(diag_test::kGd25q128Id);
    expectVerdict(kRefused, identity, Outcome::Failed, "unidentified");
    expectVerdict({}, identity, Outcome::Failed, "unidentified");
    expectVerdict(std::unexpected(PlatformError::WriteProtected), identity,
                  Outcome::Failed, "write_protected");
}

// uses-cert: stamp GOLD 5F06-28B5-1DC5-A6E4
TEST(FlashU3Check, FailsAnIdentifiedPartAfterAFailedCall)
{
    expectVerdict(std::unexpected(PlatformError::Driver),
                  accepted(FlashPart::Gd25q128, diag_test::kGd25q128Id),
                  Outcome::Failed, "unidentified");
}
