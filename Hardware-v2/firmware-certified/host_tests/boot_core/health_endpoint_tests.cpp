// uses-cert: stamp-file GOLD 4F74-9773-8CF6-CBF9
/// @file
/// Host tests of the health endpoint: a pure query that never changes the
/// confirmation of the running image.

#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/health_endpoint.hpp"
#include "boot/health_render.hpp"
#include "boot/health_report.hpp"
#include "boot/http_constants.hpp"
#include "boot/http_types.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// Firmware name of the sample build.
constexpr char kSampleFirmware[] = "digiradio-v2";

/// Health of a board that is working, past the stability window.
// uses-cert: stamp GOLD 12EF-D59D-1AA9-FB93
boot::HealthReport matureReport()
{
    boot::HealthReport report{};
    report.snapshot = boot::HealthSnapshot{
        at(boot::kStabilityWindow + boot_test::kSampleUptime), true,
        true,
        false, boot::HistoryHealth::Ok};
    report.reset = boot::ResetKind::PowerOn;
    report.abnormalCount = 0;
    report.slot.index = boot::SlotNumber{0};
    report.slot.content = boot::SlotContent::Production;
    report.slot.safeAvailable = true;
    report.confirmed = false;
    return report;
}

/// Request of the given method to the health path.
// uses-cert: stamp GOLD CEFF-0235-9666-036F
boot::HttpRequest healthRequest(boot::HttpMethod method)
{
    return boot::HttpRequest{method, boot::kHealthPath, {}};
}

}  // namespace

/// Fixture with the health endpoint and the fakes whose calls must not
/// change: the boot control and the reset history behind the guard.
// uses-cert: stamp GOLD 9094-BE9D-F3F1-B3B9
class HealthEndpointTest : public ::testing::Test {
protected:
    /// Builds the endpoint over the fixture's health source.
    // uses-cert: stamp GOLD 7FB9-6BF2-D7D1-FFC6
    HealthEndpointTest() : endpoint_(health_, boot::BuildInfo{kSampleFirmware})
    {
        health_.setReport(matureReport());
        history_.setAbnormalCount(2);
    }

    fakes::CallLog log_;
    fakes::FakeHealthSource health_;
    fakes::FakeBootControl control_{log_};
    fakes::FakeResetHistory history_{log_};
    boot::HealthEndpoint endpoint_;
};

/// The answer is the health card rendered from the report, with status Ok.
// uses-cert: stamp GOLD A479-7AD0-E6C8-5970
TEST_F(HealthEndpointTest, AnswersTheRenderedHealthCard)
{
    const boot::HttpResponse response =
        endpoint_.handle(healthRequest(boot::HttpMethod::Get));
    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body,
              boot::renderHealth(matureReport(),
                                 boot::BuildInfo{kSampleFirmware}));
}

/// Reading the health a thousand times, past the stability window, never
/// confirms, rejects, selects or restarts anything, and leaves the counter.
// uses-cert: stamp GOLD 70A7-B8B6-DB2B-6B94
TEST_F(HealthEndpointTest, RepeatedReadsNeverChangeTheBootState)
{
    for (std::size_t read = 0; read < boot_test::kRepeatedHealthReads;
         ++read) {
        static_cast<void>(
            endpoint_.handle(healthRequest(boot::HttpMethod::Get)));
    }
    EXPECT_TRUE(log_.calls().empty());
    EXPECT_EQ(history_.abnormalCount().value(), 2U);
}

/// A POST is not a health query and gets no health card.
// uses-cert: stamp GOLD 5B7B-2E93-801A-344B
TEST_F(HealthEndpointTest, PostIsNotServed)
{
    const boot::HttpResponse response =
        endpoint_.handle(healthRequest(boot::HttpMethod::Post));
    EXPECT_EQ(response.status, boot::HttpStatus::NotFound);
}

/// A PUT is not a health query and gets no health card.
// uses-cert: stamp GOLD 3BC1-5D00-22B0-E581
TEST_F(HealthEndpointTest, PutIsNotServed)
{
    const boot::HttpResponse response =
        endpoint_.handle(healthRequest(boot::HttpMethod::Put));
    EXPECT_EQ(response.status, boot::HttpStatus::NotFound);
}
