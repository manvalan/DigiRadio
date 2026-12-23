// uses-cert: stamp-file GOLD 00A9-D84B-89EA-3703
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
// uses-cert: stamp GOLD 9042-6784-C9B2-2E0D
storage::FlashIdentity accepted(FlashPart part, storage::JedecId id)
{
    return {.part = part, .readId = id};
}

/// The identity of an answer that was not accepted.
// uses-cert: stamp GOLD 44A9-5169-5684-D030
storage::FlashIdentity refused(storage::JedecId id)
{
    return {.part = std::nullopt, .readId = id};
}

/// Tells a new check of one identification and expects its reading.
// uses-cert: stamp GOLD 8529-71A8-ADCC-3CC9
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

// uses-cert: stamp GOLD 0EC4-26EE-1E29-353F
TEST(FlashU3Check, IsNotReadBeforeAnIdentify)
{
    const FlashU3Check check;
    expectReading(check, Outcome::NotRun, "not_read");
}

// uses-cert: stamp GOLD C57B-F5DC-E9A3-9380
TEST(FlashU3Check, PassesForBothAcceptedParts)
{
    expectVerdict({}, accepted(FlashPart::Gd25q128, diag_test::kGd25q128Id),
                  Outcome::Passed, "ok C84018");
    expectVerdict({},
                  accepted(FlashPart::W25q128jv, diag_test::kW25q128jvId),
                  Outcome::Passed, "ok EF4018");
}

// uses-cert: stamp GOLD 088F-6CEA-2C32-D808
TEST(FlashU3Check, FailsWhenNothingAnswers)
{
    for (const auto id : {diag_test::kHighId, diag_test::kLowId}) {
        expectVerdict(std::unexpected(PlatformError::Nack), refused(id),
                      Outcome::Failed,
                      id == diag_test::kHighId ? "absent ff ff ff"
                                               : "absent 00 00 00");
    }
}

// uses-cert: stamp GOLD C86E-9AA8-FBC3-4CBD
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

// uses-cert: stamp GOLD AA97-4658-14F9-A204
TEST(FlashU3Check, LeavesTheSampleOutOfAPass)
{
    FlashU3Check check;
    check.noteIdleSample({core::PinLevel::Low, core::PinLevel::High});
    check.onIdentify(
        {}, accepted(FlashPart::Gd25q128, diag_test::kGd25q128Id), kAt);
    expectReading(check, Outcome::Passed, "ok C84018");
}

// uses-cert: stamp GOLD F8E5-15AC-D664-ECEC
TEST(FlashU3Check, FailsForAPartThatIsNotU3)
{
    expectVerdict(kRefused, refused(diag_test::kW25q16jwId), Outcome::Failed,
                  "wrong_part EF6015");
    expectVerdict(kRefused, refused(diag_test::kStrangerId), Outcome::Failed,
                  "unknown_part C22018");
}

// uses-cert: stamp GOLD 5FB7-7B2A-4091-6595
TEST(FlashU3Check, NeverPassesAPartAcceptedForAnotherSocket)
{
    expectVerdict({}, accepted(FlashPart::W25q16jw, diag_test::kW25q16jwId),
                  Outcome::Failed, "wrong_part EF6015");
}

// uses-cert: stamp GOLD 888D-04DC-BE45-7CF7
TEST(FlashU3Check, FailsWithoutAnId)
{
    const storage::FlashIdentity none{};
    expectVerdict(std::unexpected(PlatformError::Driver), none,
                  Outcome::Failed, "spi_error");
    expectVerdict({}, none, Outcome::Failed, "spi_error");
    expectVerdict(std::unexpected(PlatformError::NotPowered), none,
                  Outcome::Failed, "bus_unavailable");
}

// uses-cert: stamp GOLD EEC6-836E-3EA8-A4DE
TEST(FlashU3Check, FailsAnAcceptedIdThatTheDriverDoesNotHold)
{
    const auto identity = refused(diag_test::kGd25q128Id);
    expectVerdict(kRefused, identity, Outcome::Failed, "unidentified");
    expectVerdict({}, identity, Outcome::Failed, "unidentified");
    expectVerdict(std::unexpected(PlatformError::WriteProtected), identity,
                  Outcome::Failed, "write_protected");
}

// uses-cert: stamp GOLD C04C-40E6-C118-A303
TEST(FlashU3Check, FailsAnIdentifiedPartAfterAFailedCall)
{
    expectVerdict(std::unexpected(PlatformError::Driver),
                  accepted(FlashPart::Gd25q128, diag_test::kGd25q128Id),
                  Outcome::Failed, "unidentified");
}
