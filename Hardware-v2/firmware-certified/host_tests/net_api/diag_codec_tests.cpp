// uses-cert: stamp-file GOLD 8184-D2F4-B8B8-7988
/// @file
/// The exact body of GET /api/diag.

#include <string>

#include <gtest/gtest.h>

#include "api/diag_codec.hpp"
#include "api/json_reader.hpp"
#include "diag_test_report.hpp"

namespace {

using api::CheckOutcome;
using api_test::check;

/// The counts and the verdict of a body, as "ok passed failed skipped".
// uses-cert: stamp GOLD B419-6224-34AA-8577
std::string summaryOf(const api::DiagReport &report)
{
    const std::string body = api::serializeDiag(report);
    const std::string head = body.substr(0, body.find(",\"serial\""));
    return head;
}

/// A report with the given checks only.
// uses-cert: stamp GOLD 93B4-0292-BA5C-2F56
api::DiagReport reportOf(std::vector<api::DiagCheck> checks)
{
    api::DiagReport report;
    report.checks = std::move(checks);
    return report;
}

/// With no check nothing was verified, so the board is not ok.
// uses-cert: stamp GOLD 673C-BB50-C895-4F87
TEST(DiagCodecTest, NoCheckIsNotOk)
{
    EXPECT_EQ(summaryOf(reportOf({})),
              R"({"ok":false,"passed":0,"failed":0,"skipped":0)");
}

/// Every check measured good gives ok.
// uses-cert: stamp GOLD DEE7-2D81-2AB6-1CAD
TEST(DiagCodecTest, AllMeasuredGoodIsOk)
{
    const auto report = reportOf({check("a", CheckOutcome::MeasuredOk),
                                  check("b", CheckOutcome::MeasuredOk)});

    EXPECT_EQ(summaryOf(report),
              R"({"ok":true,"passed":2,"failed":0,"skipped":0)");
}

/// A check that did not run is a skip, and the board is not ok.
// uses-cert: stamp GOLD 1E2D-A4FD-591C-B8F6
TEST(DiagCodecTest, ACheckNotRunIsSkippedAndNotOk)
{
    const auto report = reportOf({check("a", CheckOutcome::MeasuredOk),
                                  check("b", CheckOutcome::NotRun)});

    EXPECT_EQ(summaryOf(report),
              R"({"ok":false,"passed":1,"failed":0,"skipped":1)");
}

/// A failed check makes the board not ok.
// uses-cert: stamp GOLD 72CC-E802-A64B-CC65
TEST(DiagCodecTest, AFailedCheckIsNotOk)
{
    const auto report = reportOf({check("a", CheckOutcome::MeasuredOk),
                                  check("b", CheckOutcome::MeasuredFailed)});

    EXPECT_EQ(summaryOf(report),
              R"({"ok":false,"passed":1,"failed":1,"skipped":0)");
}

/// A check nobody filled in is not a pass.
// uses-cert: stamp GOLD 6B91-6846-0906-0B77
TEST(DiagCodecTest, AnUnfilledCheckIsASkip)
{
    EXPECT_EQ(summaryOf(reportOf({api::DiagCheck{}})),
              R"({"ok":false,"passed":0,"failed":0,"skipped":1)");
}

/// The whole body, member by member as the legacy firmware writes it.
// uses-cert: stamp GOLD EE5C-908C-8824-21DE
TEST(DiagCodecTest, WritesTheLegacyBody)
{
    api::DiagReport report = reportOf(
        {check("si4684", CheckOutcome::MeasuredOk),
         check("battery", CheckOutcome::NotRun),
         check("wifi", CheckOutcome::MeasuredFailed)});
    report.eui64 = api_test::kDiagEui;
    report.firmware = api_test::sampleFirmware();
    report.system = api_test::sampleSystem();

    EXPECT_EQ(api::serializeDiag(report), api_test::kSampleDiagBody);
}

/// Figures that were not read are not made up.
// uses-cert: stamp GOLD 8291-C7E7-02F3-0E0E
TEST(DiagCodecTest, UnreadFiguresAreLeftOut)
{
    EXPECT_EQ(api::serializeDiag(reportOf({})),
              R"({"ok":false,"passed":0,"failed":0,"skipped":0,)"
              R"("serial":"unknown",)"
              R"("firmware":{},"checks":[],"system":{}})");
}

/// A blank EEPROM gives the unknown serial, as in the health card.
// uses-cert: stamp GOLD 9862-29E0-6264-3547
TEST(DiagCodecTest, ShowsABlankEuiAsUnknown)
{
    api::DiagReport report = reportOf({});
    report.eui64 = api_test::kErasedDiagEui;

    EXPECT_NE(api::serializeDiag(report).find(R"("serial":"unknown")"),
              std::string::npos);
}

/// A detail with quotes and control characters stays valid JSON.
// uses-cert: stamp GOLD B0EA-0219-047F-6E85
TEST(DiagCodecTest, EscapesTheDetail)
{
    const auto body = api::serializeDiag(reportOf(
        {api::DiagCheck{"wifi", CheckOutcome::MeasuredOk, "\"a\\\n"}}));

    const auto parsed = api::JsonReader::parse(body);

    ASSERT_TRUE(parsed.has_value()) << body;
    EXPECT_EQ(parsed->array("checks")->object(0)->text("detail"), "\"a\\\n");
}

}  // namespace
