// uses-cert: stamp-file GOLD BD9B-DF11-DDA6-2E88
/// @file
/// Host tests of a write of the stable boot that the storage refuses: it is
/// tried again, it rejects nothing and it only holds the confirmation back.

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/consent_endpoint.hpp"
#include "application_fixtures.hpp"

namespace {

using test_time::at;

/// A board on trial, with one abnormal reset counted, whose storage refuses
/// the writes from the start order on.
// uses-cert: stamp GOLD EF11-49E7-45D0-EF1E
class FailedStableWriteTest : public ApplicationTest {
protected:
    /// Records the boot, then breaks the writes.
    // uses-cert: stamp GOLD 6A34-017D-38F7-BFDD
    FailedStableWriteTest()
    {
        guarding_.history.setAbnormalCount(1);
        static_cast<void>(app_.startOrder());
        guarding_.history.failWrites();
    }

    /// One confirm tick at the uptime.
    // uses-cert: stamp GOLD 3146-2010-73D6-59ED
    void tickAt(core::Delay<core::ms> uptime)
    {
        static_cast<void>(app_.confirmTick(at(uptime)));
    }

    /// The answer of a POST that gives the consent.
    // uses-cert: stamp GOLD EA4F-0D96-6A16-F5B3
    boot::HttpResponse post()
    {
        boot::ConsentEndpoint endpoint{conditions_.consent,
                                       conditions_.progress};
        return endpoint.handle(boot::HttpRequest{
            boot::HttpMethod::Post, boot::kConfirmConsentPath, ""});
    }

    boot::Application app_{services()};
};

}  // namespace

// uses-cert: stamp GOLD E6AB-98B0-54F0-4664
TEST_F(FailedStableWriteTest, TheImageIsNeitherRejectedNorConfirmed)
{
    tickAt(boot_test::kOneHourMs);
    tickAt(boot_test::kOneHourMs + boot::kConfirmPoll);
    EXPECT_EQ(log_.countOf("control.reject"), 0U);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
    EXPECT_EQ(conditions_.stability.write(), boot::StableWrite::Failed);
    EXPECT_TRUE(guarding_.guard.historyError().has_value());
    EXPECT_EQ(guarding_.history.abnormalCount().value(), 1);
}

// uses-cert: stamp GOLD 65CB-51DB-7DA7-0A83
TEST_F(FailedStableWriteTest, TheNextTickTriesAgainAndThenConfirms)
{
    tickAt(boot_test::kOneHourMs);
    guarding_.history.restoreWrites();
    tickAt(boot_test::kOneHourMs + boot::kConfirmPoll);
    EXPECT_EQ(conditions_.stability.write(), boot::StableWrite::Recorded);
    EXPECT_EQ(guarding_.history.abnormalCount().value(), 0);
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
}

// uses-cert: stamp GOLD 4665-4FEB-8AA4-ABB7
TEST_F(FailedStableWriteTest, TheConsentIsNotReadyUntilTheWriteSucceeds)
{
    static_cast<void>(conditions_.consent.withdraw());
    tickAt(boot_test::kOneHourMs);
    const boot::HttpResponse refused = post();
    EXPECT_EQ(refused.status, boot::HttpStatus::Conflict);
    EXPECT_NE(refused.body.find("\"error\":\"not_ready\""),
              std::string::npos);
    guarding_.history.restoreWrites();
    tickAt(boot_test::kOneHourMs + boot::kConfirmPoll);
    EXPECT_EQ(post().status, boot::HttpStatus::Ok);
}

/// Before the stable uptime nothing is tried.
// uses-cert: stamp GOLD 69FC-182C-1F64-263C
TEST_F(FailedStableWriteTest, NothingIsTriedBeforeTheStableUptime)
{
    tickAt(core::convertTo<core::ms>(boot::kGuardStableUptime)
           - boot::kConfirmPoll);
    EXPECT_EQ(conditions_.stability.write(), boot::StableWrite::Pending);
}
