// uses-cert: stamp-file GOLD 7CA7-37BE-2500-0103
/// @file
/// Host tests of the compact BLE status: its members, its bound and the
/// endpoint the BLE status command reaches.

#include <array>
#include <string>
#include <utility>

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
// uses-cert: stamp GOLD 7D71-7E8C-C5ED-8641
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
        boot::LinkInfo{ble_maint_test::kExampleRssiDbm, {}, 1,
                       boot::StationPowerSave::MinModem};
    report.radio.ble = boot::BleStatus::Running;
    return report;
}

/// Every member at its longest value.
// uses-cert: stamp GOLD 7D57-7BC9-0366-6E33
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
    report.radio.stack = {
        boot::NetworkStackStatus::Retrying,
        boot::StackAttempts{ble_maint_test::kLargestAttempts}};
    return report;
}

/// True when the text holds the piece.
// uses-cert: stamp GOLD A3C1-AF41-F416-DE7F
bool holds(const std::string& text, const std::string& piece)
{
    return text.find(piece) != std::string::npos;
}

/// Status with every subsystem in the given state.
// uses-cert: stamp GOLD 64D0-7CBA-114E-F6C3
std::string statusWithAll(SubsystemState state)
{
    const SubsystemStates all{state, state, state, state, state};
    return renderCompactStatus(exampleReport(), CompactExtras{"fw", all});
}

/// Health source that always gives the example report.
// uses-cert: stamp GOLD 0E2E-B226-BAA3-C5E7
class ExampleSource final : public boot::IHealthSource {
public:
    /// The example report.
    // uses-cert: stamp GOLD 0416-AD14-26D1-0C4F
    boot::HealthReport report() const override
    {
        return exampleReport();
    }
};

/// Fixture: the endpoint over the example source.
// uses-cert: stamp GOLD 9C09-C0B8-D098-2D12
class CompactEndpointFixture : public ::testing::Test {
protected:
    ExampleSource source_;
    boot::BtStatusCell bt_;
    boot::SafeReturnStatusCell safeReturn_;
    ble_maint::CompactStatusEndpoint endpoint_{
        source_, boot::BuildInfo{"fw-1"}, bt_, safeReturn_};

    /// The body of a GET of the status.
    // uses-cert: stamp GOLD 9EBE-6011-5665-0742
    std::string statusBody()
    {
        return endpoint_.handle({boot::HttpMethod::Get, {}, {}}).body;
    }
};

/// The subsystem members when only the Bluetooth one has the given letter.
// uses-cert: stamp GOLD 59A9-E521-0D63-C00B
std::string subsystemsWithBt(const std::string& letter)
{
    return R"("a":"-","d":"-","r":"-","b":")" + letter + R"(","c":"-"})";
}

/// The letter every status of the Bluetooth module has in the answer.
constexpr auto kBtLetters =
    std::to_array<std::pair<boot::BtStatus, const char*>>({
        {boot::BtStatus::NotStarted, "-"},
        {boot::BtStatus::AnalogOff, "-"},
        {boot::BtStatus::Resetting, "N"},
        {boot::BtStatus::WaitingModule, "N"},
        {boot::BtStatus::WaitingDsp, "N"},
        {boot::BtStatus::Configuring, "N"},
        {boot::BtStatus::Ready, "P"},
        {boot::BtStatus::NoAnswer, "F"},
        {boot::BtStatus::SettingsNotPersisted, "F"},
        {boot::BtStatus::SettingsRefused, "F"},
        {boot::BtStatus::RoleUnsupported, "F"},
        {boot::BtStatus::Stopped, "-"},
    });

static_assert(kBtLetters.size() ==
              std::to_underlying(boot::BtStatus::Stopped) + 1);

}  // namespace

/// The members, in order, with the uptime in seconds.
// uses-cert: stamp GOLD 24FF-16F1-906E-38AF
TEST(CompactStatus, RendersTheFixedMembers)
{
    const std::string expected =
        R"({"fw":"fw-1","up":61,"slot":1,"conf":true,"rst":"panic",)"
        R"("wifi":"on","rssi":-57,"ble":"running",)"
        R"("stack":"started","stack_attempts":0,)"
        R"("a":"-","d":"-","r":"-","b":"-","c":"-"})";

    EXPECT_EQ(renderCompactStatus(exampleReport(), CompactExtras{"fw-1"}),
              expected);
}

/// Without a link the signal is null.
// uses-cert: stamp GOLD 8EFD-05D7-EFAB-7269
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
// uses-cert: stamp GOLD 0CA3-43B9-3138-F6EB
TEST(CompactStatus, WorstCaseFitsTheLimit)
{
    const std::string huge(ble_maint_test::kHugeFirmwareChars, 'x');
    const auto text = renderCompactStatus(
        worstReport(),
        CompactExtras{huge, {}, boot::SafeReturnStatus::SafeMissing});
    RecordProperty("worst_bytes", std::to_string(text.size()));

    EXPECT_TRUE(isFlatJsonObject(text)) << text;
    EXPECT_LE(text.size(), ble_maint::kBleStatusMaxBytes);
    EXPECT_EQ(text.size(), ble_maint::compactStatusWorstBytes());
}

/// The bound computed from the longest members is inside the limit.
// uses-cert: stamp GOLD 4500-315B-E1CD-C025
TEST(CompactStatus, ComputedBoundIsInsideTheLimit)
{
    EXPECT_GT(ble_maint::compactStatusWorstBytes(), 0U);
    EXPECT_LE(ble_maint::compactStatusWorstBytes(),
              ble_maint::kBleStatusMaxBytes);
}

/// A firmware of the longest length is shown whole.
// uses-cert: stamp GOLD 2E86-9595-9552-9879
TEST(CompactStatus, FirmwareAtTheLimitIsWhole)
{
    const std::string firmware(ble_maint::kBleStatusFirmwareChars, 'v');

    const auto text =
        renderCompactStatus(exampleReport(), CompactExtras{firmware});

    EXPECT_TRUE(holds(text, R"("fw":")" + firmware + R"(",)"));
}

/// A longer firmware is cut to the length and ends with the mark.
// uses-cert: stamp GOLD FE7F-4B0C-4478-AC41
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
// uses-cert: stamp GOLD 772C-7130-D56E-CAF6
TEST(CompactStatus, UnsafeFirmwareBytesAreReplaced)
{
    const auto text = renderCompactStatus(
        exampleReport(), CompactExtras{"a\"b\\c\nd\xC3"});

    EXPECT_TRUE(holds(text, R"("fw":"a?b?c?d?",)")) << text;
    EXPECT_TRUE(isFlatJsonObject(text));
}

/// With the stack down the BLE is the only card left: it says the stack is
/// being retried, and how many starts failed.
// uses-cert: stamp GOLD BD62-6B4A-7E47-C2B6
TEST(CompactStatus, StackRetryingIsInTheStatus)
{
    boot::HealthReport report = exampleReport();
    report.radio.stack = {
        boot::NetworkStackStatus::Retrying,
        boot::StackAttempts{ble_maint_test::kShownAttempts}};

    const auto text = renderCompactStatus(report, CompactExtras{"fw"});

    EXPECT_TRUE(holds(text, R"("stack":"retrying","stack_attempts":3,)"))
        << text;
    EXPECT_TRUE(isFlatJsonObject(text));
}

/// Each state of a subsystem has its own letter.
// uses-cert: stamp GOLD F8D2-4BCB-6E95-B393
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
// uses-cert: stamp GOLD E67A-9707-E549-DFF8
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
// uses-cert: stamp GOLD A832-4536-0AFE-8CB8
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
// uses-cert: stamp GOLD 8D5A-AF39-086F-6E30
TEST_F(CompactEndpointFixture, GetAnswersTheCompactStatus)
{
    const auto response =
        endpoint_.handle({boot::HttpMethod::Get, {}, {}});

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body, renderCompactStatus(exampleReport(),
                                                 CompactExtras{"fw-1"}));
    EXPECT_TRUE(isFlatJsonObject(response.body));
}

/// A failed return and the minimal mode are told over the BLE.
// uses-cert: stamp GOLD 8C2D-2293-0469-5751
TEST_F(CompactEndpointFixture, RecoveryIsShownWhenItFailed)
{
    safeReturn_.set(boot::SafeReturnStatus::Failed);
    const auto failed = endpoint_.handle({boot::HttpMethod::Get, {}, {}});
    safeReturn_.set(boot::SafeReturnStatus::MinimalMode);
    const auto minimal = endpoint_.handle({boot::HttpMethod::Get, {}, {}});

    EXPECT_TRUE(holds(failed.body, R"("c":"-","rec":"failed"})"));
    EXPECT_TRUE(holds(minimal.body, R"("c":"-","rec":"minimal"})"));
}

/// The stack down with no safe image to leave for is told over the BLE, the
/// only way left to read it.
// uses-cert: stamp GOLD 9612-C5E9-7B08-9D67
TEST_F(CompactEndpointFixture, RecoveryIsShownWhenTheSafeImageIsMissing)
{
    safeReturn_.set(boot::SafeReturnStatus::SafeMissing);
    const auto missing = endpoint_.handle({boot::HttpMethod::Get, {}, {}});

    EXPECT_TRUE(holds(missing.body, R"("c":"-","rec":"safe_missing"})"));
}

/// The status is read-only: a POST is not served.
// uses-cert: stamp GOLD 5E9B-08B7-7F04-1D4C
TEST_F(CompactEndpointFixture, PostIsNotServed)
{
    const auto response =
        endpoint_.handle({boot::HttpMethod::Post, {}, {}});

    EXPECT_EQ(response.status, boot::HttpStatus::NotFound);
}

/// The BLE status command reaches the compact endpoint.
// uses-cert: stamp GOLD 029F-6D54-3C69-C291
TEST_F(CompactEndpointFixture, RouterStatusGivesTheCompactStatus)
{
    ble_maint::BleCommandRouter router{
        ble_maint::BleEndpoints{endpoint_, endpoint_, endpoint_}};

    const auto response = router.run(commands::CommandId::Status, {});

    EXPECT_TRUE(holds(response.body, R"("up":61,)")) << response.body;
    EXPECT_LE(response.body.size(), ble_maint::kBleStatusMaxBytes);
}

/// Every status of the Bluetooth module gives its letter; the others stay "-".
// uses-cert: stamp GOLD 2581-F9BF-8B17-B134
TEST_F(CompactEndpointFixture, EveryBtStatusHasItsLetter)
{
    for (const auto& [status, letter] : kBtLetters) {
        bt_.set(status);

        EXPECT_TRUE(holds(statusBody(), subsystemsWithBt(letter)))
            << static_cast<int>(std::to_underlying(status));
    }
}

/// The cell is read at every GET, not once.
// uses-cert: stamp GOLD 2673-39DB-E80E-36C2
TEST_F(CompactEndpointFixture, ReadsTheBtCellAtEveryRequest)
{
    bt_.set(boot::BtStatus::Ready);
    EXPECT_TRUE(holds(statusBody(), subsystemsWithBt("P")));

    bt_.set(boot::BtStatus::NoAnswer);
    EXPECT_TRUE(holds(statusBody(), subsystemsWithBt("F")));
}

/// A value outside the enumeration is shown as absent.
// uses-cert: stamp GOLD A379-6B8A-73B3-96E8
TEST_F(CompactEndpointFixture, BtValueOutsideTheEnumIsAbsent)
{
    bt_.set(static_cast<boot::BtStatus>(ble_maint_test::kOutOfRangeValue));

    EXPECT_TRUE(holds(statusBody(), subsystemsWithBt("-")));
}
