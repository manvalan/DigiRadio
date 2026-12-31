// uses-cert: stamp-file GOLD 8B38-CF55-4A8E-FE8B
/// @file
/// Host tests of the JSON rendering of the health report.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/health_render.hpp"
#include "boot/health_report.hpp"
#include "boot/json_constants.hpp"
#include "boot/power_save_json_constants.hpp"
#include "boot/reset_history.hpp"
#include "boot/roam_types.hpp"
#include "boot/slot_info.hpp"
#include "roam_test_constants.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// Uptime of the sample board: exactly the stability window.
constexpr core::Delay<core::ms> kSampleUptime = boot::kSafeSlotGrace;

/// Index of the slot the sample board runs from.
constexpr std::uint8_t kProductionSlot = 0;

/// Index of the second OTA slot, where the safe image lives.
constexpr std::uint8_t kSafeSlot = 1;

/// Abnormal resets in a row of the sample board.
constexpr std::uint8_t kSampleAbnormalCount = 2;

/// Firmware name of the sample build.
constexpr char kSampleFirmware[] = "digiradio-v2";

/// Firmware name with characters that must be escaped in JSON.
constexpr char kQuotedFirmware[] = "a\"b\\c";

/// Whether the station of a case has joined.
enum class Link { Up, Down };

/// What the Wi-Fi members of a case are rendered from.
// uses-cert: stamp GOLD 459B-DA6B-235C-5C53
struct WifiConditions {
    /// Whether the station has joined.
    Link link;
    /// Whether the start found credentials.
    boot::CredentialPresence credentials;
    /// Whether the network stack started.
    boot::NetworkStackStatus stack;
};

/// Stored credentials and none.
constexpr auto kStored = boot::CredentialPresence::Present;
constexpr auto kNoneStored = boot::CredentialPresence::Missing;

/// A stack that started and one that did not.
constexpr auto kStackUp = boot::NetworkStackStatus::Started;
constexpr auto kStackDown = boot::NetworkStackStatus::Failed;

/// Text of a JSON string value, quoted but not escaped.
// uses-cert: stamp GOLD 0819-D5FF-79ED-DB6E
std::string quoted(const std::string& text)
{
    return std::string(boot::kJsonQuote) + text + boot::kJsonQuote;
}

/// One JSON member: its quoted name, the name separator and the value.
// uses-cert: stamp GOLD 9994-EA63-93BF-2891
std::string member(const std::string& name, const std::string& value)
{
    return quoted(name) + boot::kJsonNameSeparator + value;
}

/// Joins the members into one JSON object, in the order given.
// uses-cert: stamp GOLD 3806-D0E6-264B-C36D
std::string object(const std::vector<std::string>& members)
{
    std::string text = boot::kJsonObjectOpen;
    for (std::size_t index = 0; index < members.size(); ++index) {
        if (index != 0) {
            text += boot::kJsonFieldSeparator;
        }
        text += members[index];
    }
    return text + boot::kJsonObjectClose;
}

/// Health of a board that is working and has nothing to report.
// uses-cert: stamp GOLD 61FD-94FA-F7E2-523F
boot::HealthReport healthyReport()
{
    boot::HealthReport report{};
    report.snapshot = boot::HealthSnapshot{at(kSampleUptime), true, true,
                                           false, boot::HistoryHealth::Ok};
    report.reset = boot::ResetKind::PowerOn;
    report.abnormalCount = 0;
    report.slot.index = boot::SlotNumber{kProductionSlot};
    report.slot.content = boot::SlotContent::Production;
    report.slot.safeAvailable = true;
    report.confirmed = false;
    return report;
}

/// The link of the sample node.
// uses-cert: stamp GOLD BB67-E4AB-B1FB-4161
boot::LinkInfo sampleLink()
{
    return boot::LinkInfo{roam_test::kSampleRssi, roam_test::kSampleBssid,
                          roam_test::kSampleChannel,
                          boot::StationPowerSave::None};
}

/// The roaming of the sample board, ended by the given failure.
// uses-cert: stamp GOLD 0EBB-143F-F4BC-C84B
boot::RoamStats sampleRoam(boot::BootError error)
{
    return boot::RoamStats{roam_test::kSampleMoves, error};
}

/// Adds the members of a station that is not connected and never moved.
// uses-cert: stamp GOLD B8FB-3177-9B2C-BF82
void appendIdleRadio(std::vector<std::string>& members)
{
    members.push_back(member(boot::kJsonRssiField, boot::kJsonNull));
    members.push_back(member(boot::kJsonBssidField, boot::kJsonNull));
    members.push_back(member(boot::kJsonChannelField, boot::kJsonNull));
    members.push_back(member(boot::kJsonPowerSaveField, boot::kJsonNull));
    members.push_back(member(boot::kJsonRoamMovesField, "0"));
    members.push_back(member(boot::kJsonRoamErrorField, boot::kJsonNull));
    members.push_back(member(boot::kJsonBleField,
                             quoted(boot::kJsonBleNotStarted)));
    members.push_back(member(
        boot::kJsonNetworkField,
        object({member(boot::kJsonStackField, quoted("started")),
                member(boot::kJsonStackAttemptsField, "0"),
                member(boot::kJsonAppServerField, quoted("waiting")),
                member(boot::kJsonEventLoopField, quoted("ready"))})));
}

/// Build information of the sample firmware.
// uses-cert: stamp GOLD CFD9-5F27-7BC1-1967
boot::BuildInfo sampleBuild()
{
    return boot::BuildInfo{kSampleFirmware};
}

/// A board in the given Wi-Fi conditions.
// uses-cert: stamp GOLD 1C67-5079-2C13-7C8F
boot::HealthReport wifiReport(WifiConditions conditions)
{
    boot::HealthReport report = healthyReport();
    report.snapshot.wifiConnected = conditions.link == Link::Up;
    report.radio.credentials = conditions.credentials;
    report.radio.stack.status = conditions.stack;
    return report;
}

/// The two Wi-Fi members as they follow one another on the card.
// uses-cert: stamp GOLD D460-76DD-CFEE-F76F
std::string wifiMembers(const char* wifi, const char* state)
{
    return member(boot::kJsonWifiField, wifi) + boot::kJsonFieldSeparator +
           member(boot::kJsonWifiStateField, quoted(state));
}

/// The members of the card about the recovery of a healthy board.
// uses-cert: stamp GOLD 1E60-0DE2-28C1-9555
void appendIdleRecovery(std::vector<std::string>& members)
{
    members.insert(
        members.end(),
        {member(boot::kJsonConfirmedField, boot::kJsonFalse),
         member(boot::kJsonHistoryWriteField, quoted(boot::kJsonHistoryOk)),
         member(boot::kJsonHistoryErrorField, boot::kJsonNull),
         member(boot::kJsonSafeSlotField, boot::kJsonTrue),
         member(boot::kJsonResetReasonField,
                quoted(boot::kJsonResetPowerOn)),
         member(boot::kJsonAbnormalCountField, "0")});
}

}  // namespace

/// Every field of the health card is present, in the card order.
// uses-cert: stamp GOLD 5359-DF40-FD94-F1A8
TEST(HealthRender, RendersEveryFieldOfTheCard)
{
    std::vector<std::string> members{
        member(boot::kJsonFirmwareField, quoted(kSampleFirmware)),
        member(boot::kJsonSlotField, std::to_string(kProductionSlot)),
        member(boot::kJsonSlotContentField,
               quoted(boot::kJsonContentProduction)),
        member(boot::kJsonUptimeField, std::to_string(kSampleUptime.value())),
        member(boot::kJsonWifiField, boot::kJsonTrue),
        member(boot::kJsonWifiStateField,
               quoted(boot::kJsonWifiStateConnected)),
        member(boot::kJsonWifiOriginField, boot::kJsonNull),
        member(boot::kJsonHttpField, boot::kJsonTrue),
    };
    appendIdleRecovery(members);
    appendIdleRadio(members);
    const std::string expected = object(members);
    EXPECT_EQ(boot::renderHealth(healthyReport(), sampleBuild()), expected);
}

/// The uptime of the card is whole past 2^32 ms, where 32 bits would wrap.
// uses-cert: stamp GOLD F177-1A35-92D3-B630
TEST(HealthRender, TheUptimeIsWholePastThirtyTwoBits)
{
    const core::Delay<core::ms> uptime =
        core::Delay<core::ms>{std::numeric_limits<std::uint32_t>::max()} +
        kSampleUptime;
    boot::HealthReport report = healthyReport();
    report.snapshot.uptime = at(uptime);
    const std::string card = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(card.find(member(boot::kJsonUptimeField,
                               std::to_string(uptime.value()))),
              std::string::npos);
}

/// A failed write of the boot history is reported as failed.
// uses-cert: stamp GOLD 5C6E-C697-DC74-578B
TEST(HealthRender, ReportsFailedHistoryWrite)
{
    boot::HealthReport report = healthyReport();
    report.snapshot.historyWrite = boot::HistoryHealth::WriteFailed;
    const std::string json = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(json.find(member(boot::kJsonHistoryWriteField,
                               quoted(boot::kJsonHistoryFailed))),
              std::string::npos);
}

/// The safe image running from the second slot is named as such.
// uses-cert: stamp GOLD 7406-E3D0-0726-C95E
TEST(HealthRender, ReportsRunningSafeSlot)
{
    boot::HealthReport report = healthyReport();
    report.slot.index = boot::SlotNumber{kSafeSlot};
    report.slot.content = boot::SlotContent::Safe;
    const std::string json = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(json.find(member(boot::kJsonSlotField,
                               std::to_string(kSafeSlot))),
              std::string::npos);
    EXPECT_NE(json.find(member(boot::kJsonSlotContentField,
                               quoted(boot::kJsonContentSafe))),
              std::string::npos);
}

/// The reset cause and the count of abnormal resets are shown as they are.
// uses-cert: stamp GOLD 4858-FCC6-2C48-FF7D
TEST(HealthRender, ReportsResetReasonAndAbnormalCount)
{
    boot::HealthReport report = healthyReport();
    report.reset = boot::ResetKind::External;
    report.abnormalCount = kSampleAbnormalCount;
    const std::string json = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(json.find(member(boot::kJsonResetReasonField,
                               quoted(boot::kJsonResetExternal))),
              std::string::npos);
    EXPECT_NE(json.find(member(boot::kJsonAbnormalCountField,
                               std::to_string(kSampleAbnormalCount))),
              std::string::npos);
}

/// Lost Wi-Fi and an unanswered HTTP probe are shown as false.
// uses-cert: stamp GOLD E9EC-22CA-A4B0-B48C
TEST(HealthRender, ReportsLostWifiAndSilentHttp)
{
    boot::HealthReport report = healthyReport();
    report.snapshot.wifiConnected = false;
    report.snapshot.httpResponding = false;
    const std::string json = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(json.find(member(boot::kJsonWifiField, boot::kJsonFalse)),
              std::string::npos);
    EXPECT_NE(json.find(member(boot::kJsonHttpField, boot::kJsonFalse)),
              std::string::npos);
}

/// The namespace the joined network comes from is named.
// uses-cert: stamp GOLD A9E2-572B-32EB-4EA3
TEST(HealthRender, NamesTheOriginOfTheNetwork)
{
    boot::HealthReport report = healthyReport();
    report.radio.origin = boot::CredentialOrigin::SafeCopy;
    EXPECT_NE(boot::renderHealth(report, sampleBuild())
                  .find(member(boot::kJsonWifiOriginField,
                               quoted(boot::kJsonOriginSafeCopy))),
              std::string::npos);
    report.radio.origin = boot::CredentialOrigin::Production;
    EXPECT_NE(boot::renderHealth(report, sampleBuild())
                  .find(member(boot::kJsonWifiOriginField,
                               quoted(boot::kJsonOriginProduction))),
              std::string::npos);
}

/// A confirmed image with no safe slot is shown as confirmed.
// uses-cert: stamp GOLD D8DE-BBDE-A56B-0034
TEST(HealthRender, ReportsConfirmedImageWithoutSafeSlot)
{
    boot::HealthReport report = healthyReport();
    report.confirmed = true;
    report.slot.safeAvailable = false;
    const std::string json = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(json.find(member(boot::kJsonConfirmedField, boot::kJsonTrue)),
              std::string::npos);
    EXPECT_NE(json.find(member(boot::kJsonSafeSlotField, boot::kJsonFalse)),
              std::string::npos);
}

/// A counter that cannot be read is shown as null, never as a made-up count.
// uses-cert: stamp GOLD DA2A-4ADC-26D1-1C53
TEST(HealthRender, ShowsNullAbnormalCountWhenUnreadable)
{
    boot::HealthReport report = healthyReport();
    report.abnormalCount = std::nullopt;
    const std::string json = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(json.find(member(boot::kJsonAbnormalCountField,
                               boot::kJsonNull)),
              std::string::npos);
}

/// A failed read of the boot history is reported as read_failed.
// uses-cert: stamp GOLD 31C8-D7A3-51C8-CA2E
TEST(HealthRender, ReportsReadFailedHistoryError)
{
    boot::HealthReport report = healthyReport();
    report.historyError = boot::HistoryError::ReadFailed;
    const std::string json = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(json.find(member(boot::kJsonHistoryErrorField,
                               quoted(boot::kJsonHistoryReadFailed))),
              std::string::npos);
}

/// A failed write of the boot history is reported as write_failed.
// uses-cert: stamp GOLD 09DC-80F9-D5F1-D343
TEST(HealthRender, ReportsWriteFailedHistoryError)
{
    boot::HealthReport report = healthyReport();
    report.historyError = boot::HistoryError::WriteFailed;
    const std::string json = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(json.find(member(boot::kJsonHistoryErrorField,
                               quoted(boot::kJsonHistoryWriteFailed))),
              std::string::npos);
}

/// Quotes and backslashes in the firmware name are escaped.
// uses-cert: stamp GOLD 908D-05A3-27AA-C717
TEST(HealthRender, EscapesQuotesAndBackslashesInFirmwareName)
{
    const std::string json = boot::renderHealth(
        healthyReport(), boot::BuildInfo{kQuotedFirmware});
    EXPECT_NE(json.find(member(boot::kJsonFirmwareField,
                               R"("a\"b\\c")")),
              std::string::npos);
}

/// The joined node is reported with its signal, address and channel.
// uses-cert: stamp GOLD B2B0-7337-ED66-25E0
TEST(HealthRender, ReportsTheJoinedNode)
{
    boot::HealthReport report = healthyReport();
    report.radio.link = sampleLink();
    const std::string json = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(json.find(member(boot::kJsonRssiField, "-62")),
              std::string::npos);
    EXPECT_NE(json.find(member(boot::kJsonBssidField,
                               quoted("a0:0b:c0:d0:1e:ff"))),
              std::string::npos);
    EXPECT_NE(json.find(member(boot::kJsonChannelField, "11")),
              std::string::npos);
}

/// The moves and the last roaming failure are reported by name.
// uses-cert: stamp GOLD 4E2D-E47F-FF4E-1EF5
TEST(HealthRender, ReportsTheRoamingOutcome)
{
    boot::HealthReport report = healthyReport();
    report.radio.roam = sampleRoam(boot::BootError::ScanFailed);
    const std::string json = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(json.find(member(boot::kJsonRoamMovesField, "3")),
              std::string::npos);
    EXPECT_NE(json.find(member(boot::kJsonRoamErrorField,
                               quoted(boot::kJsonScanFailed))),
              std::string::npos);
}

/// A refused move is named as such.
// uses-cert: stamp GOLD 68BB-63F0-9DD8-1ED4
TEST(HealthRender, NamesARefusedMove)
{
    boot::HealthReport report = healthyReport();
    report.radio.roam = sampleRoam(boot::BootError::RoamFailed);
    const std::string json = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(json.find(member(boot::kJsonRoamErrorField,
                               quoted(boot::kJsonRoamFailed))),
              std::string::npos);
}

/// Each state of the BLE is reported by its name, so that a client can tell
/// why the BLE is closed.
// uses-cert: stamp GOLD BA85-3085-0513-1197
TEST(HealthRender, ReportsEachBleStatusByName)
{
    using boot::BleStatus;
    const auto expected = std::to_array<std::pair<BleStatus, const char*>>({
        {BleStatus::NotStarted, boot::kJsonBleNotStarted},
        {BleStatus::NoPassword, boot::kJsonBleNoPassword},
        {BleStatus::RecordCorrupt, boot::kJsonBleRecordCorrupt},
        {BleStatus::StoreUnreadable, boot::kJsonBleStoreUnreadable},
        {BleStatus::TransportFailed, boot::kJsonBleTransportFailed},
        {BleStatus::Running, boot::kJsonBleRunning},
        {BleStatus::Locked, boot::kJsonBleLocked},
        {BleStatus::Stopped, boot::kJsonBleStopped}});

    for (const auto& [status, name] : expected) {
        boot::HealthReport report = healthyReport();
        report.radio.ble = status;
        const std::string json = boot::renderHealth(report, sampleBuild());
        EXPECT_NE(json.find(member(boot::kJsonBleField, quoted(name))),
                  std::string::npos)
            << name;
    }
}

/// Each Wi-Fi state is named right after the boolean, which stays a boolean.
// uses-cert: stamp GOLD 0F05-45D9-4CDA-77A2
TEST(HealthRender, NamesEachWifiState)
{
    const auto cases =
        std::to_array<std::pair<WifiConditions, std::string>>({
            {{Link::Up, kStored, kStackUp},
             wifiMembers(boot::kJsonTrue, "connected")},
            {{Link::Down, kStored, kStackUp},
             wifiMembers(boot::kJsonFalse, "connecting")},
            {{Link::Down, kNoneStored, kStackUp},
             wifiMembers(boot::kJsonFalse, "no_credentials")},
            {{Link::Down, kStored, kStackDown},
             wifiMembers(boot::kJsonFalse, "stack_error")}});

    for (const auto& [conditions, expected] : cases) {
        const std::string json =
            boot::renderHealth(wifiReport(conditions), sampleBuild());
        EXPECT_NE(json.find(expected), std::string::npos) << expected;
    }
}

/// A failed stack wins over missing credentials, which win over the link.
// uses-cert: stamp GOLD 39F7-8A85-2085-A635
TEST(HealthRender, RanksTheWifiStates)
{
    const auto cases =
        std::to_array<std::pair<WifiConditions, std::string>>({
            {{Link::Up, kNoneStored, kStackDown},
             wifiMembers(boot::kJsonTrue, "stack_error")},
            {{Link::Down, kNoneStored, kStackDown},
             wifiMembers(boot::kJsonFalse, "stack_error")},
            {{Link::Up, kStored, kStackDown},
             wifiMembers(boot::kJsonTrue, "stack_error")},
            {{Link::Up, kNoneStored, kStackUp},
             wifiMembers(boot::kJsonTrue, "no_credentials")}});

    for (const auto& [conditions, expected] : cases) {
        const std::string json =
            boot::renderHealth(wifiReport(conditions), sampleBuild());
        EXPECT_NE(json.find(expected), std::string::npos) << expected;
    }
}

/// A stack being retried says so, with the failed starts.
// uses-cert: stamp GOLD B089-5B64-2513-BED7
TEST(HealthNetworkTest, StackRetryingIsRendered)
{
    boot::HealthReport report = healthyReport();
    report.radio.stack = {boot::NetworkStackStatus::Retrying,
                          boot::StackAttempts{boot_test::kShownAttempts}};
    const std::string json = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(json.find(R"("network":{"stack":"retrying",)"
                        R"("stack_attempts":3,"app_server":"waiting",)"
                        R"("event_loop":"ready",)"
                        R"("checks_not_run":"stack_down"})"),
              std::string::npos)
        << json;
    EXPECT_NE(json.find(member(boot::kJsonWifiStateField,
                               quoted(boot::kJsonWifiStateStackError))),
              std::string::npos);
}

/// An application server that did not start says so.
// uses-cert: stamp GOLD D2F7-BC5D-66F3-D940
TEST(HealthNetworkTest, AppServerFailedIsRendered)
{
    boot::HealthReport report = healthyReport();
    report.radio.stack.appServer = boot::AppServerStatus::Failed;
    const std::string json = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(json.find(R"("app_server":"failed",)"
                        R"("event_loop":"ready"})"),
              std::string::npos)
        << json;
}

/// A stack that failed on trial is told as failed.
// uses-cert: stamp GOLD 0924-AA30-72AC-9D6A
TEST(HealthNetworkTest, StackFailedIsRendered)
{
    boot::HealthReport report = healthyReport();
    report.radio.stack.status = boot::NetworkStackStatus::Failed;
    const std::string json = boot::renderHealth(report, sampleBuild());
    EXPECT_NE(json.find(R"("stack":"failed")"), std::string::npos) << json;
    EXPECT_NE(json.find(R"("checks_not_run":"stack_down")"),
              std::string::npos)
        << json;
}

/// A stack that is up says nothing about checks left out.
// uses-cert: stamp GOLD A316-8B40-D783-88DF
TEST(HealthNetworkTest, NoReasonWithTheStackUp)
{
    const std::string json =
        boot::renderHealth(healthyReport(), sampleBuild());
    EXPECT_EQ(json.find("checks_not_run"), std::string::npos) << json;
}
