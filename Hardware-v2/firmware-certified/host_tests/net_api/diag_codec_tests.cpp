// uses-cert: stamp-file GOLD E817-AE2E-3A8B-A007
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
// uses-cert: stamp GOLD 5051-9D6F-C5DC-09A4
std::string summaryOf(const api::DiagReport &report)
{
    const std::string body = api::serializeDiag(report);
    const std::string head = body.substr(0, body.find(",\"serial\""));
    return head;
}

/// A report with the given checks only.
// uses-cert: stamp GOLD 8B20-4C86-FFF6-4293
api::DiagReport reportOf(std::vector<api::DiagCheck> checks)
{
    api::DiagReport report;
    report.checks = std::move(checks);
    return report;
}

/// With no check nothing was verified, so the board is not ok.
// uses-cert: stamp GOLD 3758-C975-4503-C931
TEST(DiagCodecTest, NoCheckIsNotOk)
{
    EXPECT_EQ(summaryOf(reportOf({})),
              R"({"ok":false,"passed":0,"failed":0,"skipped":0)");
}

/// Every check measured good gives ok.
// uses-cert: stamp GOLD 5EDB-3088-DBD0-BCC8
TEST(DiagCodecTest, AllMeasuredGoodIsOk)
{
    const auto report = reportOf({check("a", CheckOutcome::MeasuredOk),
                                  check("b", CheckOutcome::MeasuredOk)});

    EXPECT_EQ(summaryOf(report),
              R"({"ok":true,"passed":2,"failed":0,"skipped":0)");
}

/// A check that did not run is a skip, and the board is not ok.
// uses-cert: stamp GOLD FE43-4318-BD3C-BD59
TEST(DiagCodecTest, ACheckNotRunIsSkippedAndNotOk)
{
    const auto report = reportOf({check("a", CheckOutcome::MeasuredOk),
                                  check("b", CheckOutcome::NotRun)});

    EXPECT_EQ(summaryOf(report),
              R"({"ok":false,"passed":1,"failed":0,"skipped":1)");
}

/// A failed check makes the board not ok.
// uses-cert: stamp GOLD C05B-0927-4016-202E
TEST(DiagCodecTest, AFailedCheckIsNotOk)
{
    const auto report = reportOf({check("a", CheckOutcome::MeasuredOk),
                                  check("b", CheckOutcome::MeasuredFailed)});

    EXPECT_EQ(summaryOf(report),
              R"({"ok":false,"passed":1,"failed":1,"skipped":0)");
}

/// A check nobody filled in is not a pass.
// uses-cert: stamp GOLD 0086-64E6-E933-528B
TEST(DiagCodecTest, AnUnfilledCheckIsASkip)
{
    EXPECT_EQ(summaryOf(reportOf({api::DiagCheck{}})),
              R"({"ok":false,"passed":0,"failed":0,"skipped":1)");
}

/// The whole body, member by member as the legacy firmware writes it.
// uses-cert: stamp GOLD 08A0-8A2E-2CEC-B1F1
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
// uses-cert: stamp GOLD FEAC-8BE2-0AC1-7AA4
TEST(DiagCodecTest, UnreadFiguresAreLeftOut)
{
    EXPECT_EQ(api::serializeDiag(reportOf({})),
              R"({"ok":false,"passed":0,"failed":0,"skipped":0,)"
              R"("serial":"unknown",)"
              R"("firmware":{},"checks":[],"system":{}})");
}

/// A blank EEPROM gives the unknown serial, as in the health card.
// uses-cert: stamp GOLD C43E-9004-E493-6DB1
TEST(DiagCodecTest, ShowsABlankEuiAsUnknown)
{
    api::DiagReport report = reportOf({});
    report.eui64 = api_test::kErasedDiagEui;

    EXPECT_NE(api::serializeDiag(report).find(R"("serial":"unknown")"),
              std::string::npos);
}

/// A detail with quotes and control characters stays valid JSON.
// uses-cert: stamp GOLD 399E-5760-3133-A1B2
TEST(DiagCodecTest, EscapesTheDetail)
{
    const auto body = api::serializeDiag(reportOf(
        {api::DiagCheck{"wifi", CheckOutcome::MeasuredOk, "\"a\\\n"}}));

    const auto parsed = api::JsonReader::parse(body);

    ASSERT_TRUE(parsed.has_value()) << body;
    EXPECT_EQ(parsed->array("checks")->object(0)->text("detail"), "\"a\\\n");
}

}  // namespace
