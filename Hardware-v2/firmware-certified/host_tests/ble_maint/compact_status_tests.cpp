// uses-cert: stamp-file GOLD 4E13-AD61-2C9A-36E1
/// @file
/// Host tests of the compact BLE status: its members, its bound and the
/// endpoint the BLE status command reaches.

#include <string>

#include <gtest/gtest.h>

#include "ble_maint/ble_command_router.hpp"
#include "ble_maint/compact_status.hpp"
#include "ble_maint/compact_status_constants.hpp"
#include "ble_maint/compact_status_endpoint.hpp"
#include "compact_status_test_constants.hpp"
#include "flat_json_checker.hpp"
#include "../instant_at.hpp"

namespace {

using ble_maint::CompactExtras;
using ble_maint::renderCompactStatus;
using ble_maint::SubsystemState;
using ble_maint::SubsystemStates;
using ble_maint_test::isFlatJsonObject;

/// A connected board with a confirmed image.
// uses-cert: stamp GOLD 0CA0-9D55-7308-49F4
boot::HealthReport exampleReport()
{
    boot::HealthReport report{};
    report.snapshot.uptime =
        test_time::at(ble_maint_test::kExampleUptime);
    report.snapshot.wifiConnected = true;
    report.reset = boot::ResetKind::Panic;
    report.slot.index = boot::SlotNumber{1};
    report.confirmed = true;
    report.radio.link =
        boot::LinkInfo{ble_maint_test::kExampleRssiDbm, {}, 1};
    report.radio.ble = boot::BleStatus::Running;
    return report;
}

/// Every member at its longest value.
// uses-cert: stamp GOLD 9A10-FA69-938A-E694
boot::HealthReport worstReport()
{
    boot::HealthReport report = exampleReport();
    report.snapshot.uptime =
        test_time::at(ble_maint_test::kLongestUptime);
    report.snapshot.wifiConnected = false;
    report.reset = boot::ResetKind::DeepSleep;
    report.slot.index = boot::SlotNumber{ble_maint_test::kLargestSlot};
    report.confirmed = false;
    report.radio.link->rssi = ble_maint_test::kWorstRssiDbm;
    report.radio.ble = boot::BleStatus::TransportFailed;
    return report;
}

/// True when the text holds the piece.
// uses-cert: stamp GOLD 7AF9-814D-14BF-155F
bool holds(const std::string& text, const std::string& piece)
{
    return text.find(piece) != std::string::npos;
}

/// Status with every subsystem in the given state.
// uses-cert: stamp GOLD 194D-E2C3-F86C-7A96
std::string statusWithAll(SubsystemState state)
{
    const SubsystemStates all{state, state, state, state, state};
    return renderCompactStatus(exampleReport(), CompactExtras{"fw", all});
}

/// Health source that always gives the example report.
// uses-cert: stamp GOLD 47E5-ABA6-8219-BB1E
class ExampleSource final : public boot::IHealthSource {
public:
    /// The example report.
    // uses-cert: stamp GOLD 206C-3EC4-DD71-1966
    boot::HealthReport report() const override
    {
        return exampleReport();
    }
};

/// Fixture: the endpoint over the example source.
// uses-cert: stamp GOLD 3008-61B1-F451-908A
class CompactEndpointFixture : public ::testing::Test {
protected:
    ExampleSource source_;
    ble_maint::CompactStatusEndpoint endpoint_{source_,
                                               boot::BuildInfo{"fw-1"}};
};

}  // namespace

/// The members, in order, with the uptime in seconds.
// uses-cert: stamp GOLD F196-787B-711E-DEE2
TEST(CompactStatus, RendersTheFixedMembers)
{
    const std::string expected =
        R"({"fw":"fw-1","up":61,"slot":1,"conf":true,"rst":"panic",)"
        R"("wifi":"on","rssi":-57,"ble":"running",)"
        R"("a":"-","d":"-","r":"-","b":"-","c":"-"})";

    EXPECT_EQ(renderCompactStatus(exampleReport(), CompactExtras{"fw-1"}),
              expected);
}

/// Without a link the signal is null.
// uses-cert: stamp GOLD 99E3-5691-AEA1-ABA0
TEST(CompactStatus, NoLinkGivesANullSignal)
{
    boot::HealthReport report = exampleReport();
    report.radio.link.reset();
    report.snapshot.wifiConnected = false;

    const auto text = renderCompactStatus(report, CompactExtras{"fw"});

    EXPECT_TRUE(holds(text, R"("wifi":"off","rssi":null,)"));
    EXPECT_TRUE(isFlatJsonObject(text));
}

/// The longest status is whole, fits and is as long as the computed bound.
// uses-cert: stamp GOLD F5B0-D566-1609-68A9
TEST(CompactStatus, WorstCaseFitsTheLimit)
{
    const std::string huge(ble_maint_test::kHugeFirmwareChars, 'x');
    const auto text = renderCompactStatus(worstReport(), CompactExtras{huge});
    RecordProperty("worst_bytes", std::to_string(text.size()));

    EXPECT_TRUE(isFlatJsonObject(text)) << text;
    EXPECT_LE(text.size(), ble_maint::kBleStatusMaxBytes);
    EXPECT_EQ(text.size(), ble_maint::compactStatusWorstBytes());
}

/// The bound computed from the longest members is inside the limit.
// uses-cert: stamp GOLD 993F-5401-446A-CD88
TEST(CompactStatus, ComputedBoundIsInsideTheLimit)
{
    EXPECT_GT(ble_maint::compactStatusWorstBytes(), 0U);
    EXPECT_LE(ble_maint::compactStatusWorstBytes(),
              ble_maint::kBleStatusMaxBytes);
}

/// A firmware of the longest length is shown whole.
// uses-cert: stamp GOLD 0C97-704E-FEF8-18D7
TEST(CompactStatus, FirmwareAtTheLimitIsWhole)
{
    const std::string firmware(ble_maint::kBleStatusFirmwareChars, 'v');

    const auto text =
        renderCompactStatus(exampleReport(), CompactExtras{firmware});

    EXPECT_TRUE(holds(text, R"("fw":")" + firmware + R"(",)"));
}

/// A longer firmware is cut to the length and ends with the mark.
// uses-cert: stamp GOLD 776B-E453-A1D4-1802
TEST(CompactStatus, LongerFirmwareIsCutAndMarked)
{
    const std::string firmware(ble_maint::kBleStatusFirmwareChars + 1, 'v');
    const std::string cut =
        std::string(ble_maint::kBleStatusFirmwareChars - 1, 'v') +
        ble_maint::kBleStatusTruncationMark;

    const auto text =
        renderCompactStatus(exampleReport(), CompactExtras{firmware});

    EXPECT_TRUE(holds(text, R"("fw":")" + cut + R"(",)"));
}

/// Quotes, backslashes and control bytes never reach the JSON.
// uses-cert: stamp GOLD CF10-9525-0F19-52C4
TEST(CompactStatus, UnsafeFirmwareBytesAreReplaced)
{
    const auto text = renderCompactStatus(
        exampleReport(), CompactExtras{"a\"b\\c\nd\xC3"});

    EXPECT_TRUE(holds(text, R"("fw":"a?b?c?d?",)")) << text;
    EXPECT_TRUE(isFlatJsonObject(text));
}

/// Each state of a subsystem has its own letter.
// uses-cert: stamp GOLD C6DA-4BF8-E5BA-BFCB
TEST(CompactStatus, EverySubsystemStateHasItsLetter)
{
    EXPECT_TRUE(holds(statusWithAll(SubsystemState::Absent),
                      R"("a":"-","d":"-","r":"-","b":"-","c":"-"})"));
    EXPECT_TRUE(holds(statusWithAll(SubsystemState::NotRun),
                      R"("a":"N","d":"N","r":"N","b":"N","c":"N"})"));
    EXPECT_TRUE(holds(statusWithAll(SubsystemState::Passed),
                      R"("a":"P","d":"P","r":"P","b":"P","c":"P"})"));
    EXPECT_TRUE(holds(statusWithAll(SubsystemState::Failed),
                      R"("a":"F","d":"F","r":"F","b":"F","c":"F"})"));
}

/// Each subsystem is written under its own name.
// uses-cert: stamp GOLD 8F04-96F2-A08F-ECFC
TEST(CompactStatus, EachSubsystemHasItsOwnMember)
{
    const SubsystemStates mixed{SubsystemState::Passed,
                                SubsystemState::Failed,
                                SubsystemState::NotRun,
                                SubsystemState::Absent,
                                SubsystemState::Passed};

    const auto text =
        renderCompactStatus(exampleReport(), CompactExtras{"fw", mixed});

    EXPECT_TRUE(holds(text, R"("a":"P","d":"F","r":"N","b":"-","c":"P"})"));
}

/// A value outside its enumeration is named unknown, never read past a table.
// uses-cert: stamp GOLD BF37-8017-BB40-D100
TEST(CompactStatus, ValuesOutsideTheEnumsAreUnknown)
{
    boot::HealthReport report = exampleReport();
    report.reset =
        static_cast<boot::ResetKind>(ble_maint_test::kOutOfRangeValue);
    report.radio.ble =
        static_cast<boot::BleStatus>(ble_maint_test::kOutOfRangeValue);

    const auto text = renderCompactStatus(report, CompactExtras{"fw"});

    EXPECT_TRUE(holds(text, R"("rst":"unknown",)"));
    EXPECT_TRUE(holds(text, R"("ble":"unknown",)"));
}

/// A GET answers the compact status of the source.
// uses-cert: stamp GOLD DEFB-5A52-DD39-00C0
TEST_F(CompactEndpointFixture, GetAnswersTheCompactStatus)
{
    const auto response =
        endpoint_.handle({boot::HttpMethod::Get, {}, {}});

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body, renderCompactStatus(exampleReport(),
                                                 CompactExtras{"fw-1"}));
    EXPECT_TRUE(isFlatJsonObject(response.body));
}

/// The status is read-only: a POST is not served.
// uses-cert: stamp GOLD 5485-2A60-0F57-908F
TEST_F(CompactEndpointFixture, PostIsNotServed)
{
    const auto response =
        endpoint_.handle({boot::HttpMethod::Post, {}, {}});

    EXPECT_EQ(response.status, boot::HttpStatus::NotFound);
}

/// The BLE status command reaches the compact endpoint.
// uses-cert: stamp GOLD EDA0-2A5A-4046-6407
TEST_F(CompactEndpointFixture, RouterStatusGivesTheCompactStatus)
{
    ble_maint::BleCommandRouter router{
        ble_maint::BleEndpoints{endpoint_, endpoint_, endpoint_}};

    const auto response = router.run(commands::CommandId::Status, {});

    EXPECT_TRUE(holds(response.body, R"("up":61,)")) << response.body;
    EXPECT_LE(response.body.size(), ble_maint::kBleStatusMaxBytes);
}
