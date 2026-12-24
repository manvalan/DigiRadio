// uses-cert: stamp-file GOLD 4361-D613-DFF5-08E7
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
// uses-cert: stamp GOLD A3FB-2E6E-10C9-3E2E
class FailedStableWriteTest : public ApplicationTest {
protected:
    /// Records the boot, then breaks the writes.
    // uses-cert: stamp GOLD B751-D435-98D6-84EF
    FailedStableWriteTest()
    {
        guarding_.history.setAbnormalCount(1);
        static_cast<void>(app_.startOrder());
        guarding_.history.failWrites();
    }

    /// One confirm tick at the uptime.
    // uses-cert: stamp GOLD 7CDB-82A0-1A7B-84B0
    void tickAt(core::Delay<core::ms> uptime)
    {
        static_cast<void>(app_.confirmTick(at(uptime)));
    }

    /// The answer of a POST that gives the consent.
    // uses-cert: stamp GOLD 56F8-5C05-4BE4-83ED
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

// uses-cert: stamp GOLD 38BE-0A49-9009-4F80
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

// uses-cert: stamp GOLD EA0A-8091-BE88-651B
TEST_F(FailedStableWriteTest, TheNextTickTriesAgainAndThenConfirms)
{
    tickAt(boot_test::kOneHourMs);
    guarding_.history.restoreWrites();
    tickAt(boot_test::kOneHourMs + boot::kConfirmPoll);
    EXPECT_EQ(conditions_.stability.write(), boot::StableWrite::Recorded);
    EXPECT_EQ(guarding_.history.abnormalCount().value(), 0);
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
}

// uses-cert: stamp GOLD 1EE7-66E9-57B9-F13D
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
// uses-cert: stamp GOLD 5795-39A4-BED8-7152
TEST_F(FailedStableWriteTest, NothingIsTriedBeforeTheStableUptime)
{
    tickAt(core::convertTo<core::ms>(boot::kGuardStableUptime)
           - boot::kConfirmPoll);
    EXPECT_EQ(conditions_.stability.write(), boot::StableWrite::Pending);
}
