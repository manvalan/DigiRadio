// uses-cert: stamp-file GOLD 5A60-65B6-FAE4-CC9A
/// @file
/// Host tests of the JSON rendering of the health report.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/health_render.hpp"
#include "boot/health_report.hpp"
#include "boot/json_constants.hpp"
#include "boot/reset_history.hpp"
#include "boot/roam_types.hpp"
#include "boot/slot_info.hpp"
#include "roam_test_constants.hpp"

namespace {

/// Uptime of the sample board: exactly the stability window.
constexpr std::uint32_t kSampleUptimeMs = boot::kStabilityWindowMs;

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

/// Text of a JSON string value, quoted but not escaped.
// uses-cert: stamp GOLD A0CB-752E-ED66-4E4D
std::string quoted(const std::string& text)
{
    return std::string(boot::kJsonQuote) + text + boot::kJsonQuote;
}

/// One JSON member: its quoted name, the name separator and the value.
// uses-cert: stamp GOLD 4A5C-B580-C747-3481
std::string member(const std::string& name, const std::string& value)
{
    return quoted(name) + boot::kJsonNameSeparator + value;
}

/// Joins the members into one JSON object, in the order given.
// uses-cert: stamp GOLD C447-362E-708A-2FBB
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
// uses-cert: stamp GOLD 18BB-5DB2-DD3D-4D9F
boot::HealthReport healthyReport()
{
    boot::HealthReport report{};
    report.snapshot = boot::HealthSnapshot{kSampleUptimeMs, true, true,
                                           false, boot::HistoryHealth::Ok};
    report.reset = boot::ResetKind::PowerOn;
    report.abnormalCount = 0;
    report.slot.index = kProductionSlot;
    report.slot.content = boot::SlotContent::Production;
    report.slot.safeAvailable = true;
    report.confirmed = false;
    return report;
}

/// The link of the sample node.
// uses-cert: stamp GOLD EEF3-1B7A-161C-3D20
boot::LinkInfo sampleLink()
{
    return boot::LinkInfo{roam_test::kSampleRssi, roam_test::kSampleBssid,
                          roam_test::kSampleChannel};
}

/// The roaming of the sample board, ended by the given failure.
// uses-cert: stamp GOLD 6A72-C810-CC86-269E
boot::RoamStats sampleRoam(boot::BootError error)
{
    return boot::RoamStats{roam_test::kSampleMoves, error};
}

/// Adds the members of a station that is not connected and never moved.
// uses-cert: stamp GOLD 883D-43BB-0703-8F60
void appendIdleRadio(std::vector<std::string>& members)
{
    members.push_back(member(boot::kJsonRssiField, boot::kJsonNull));
    members.push_back(member(boot::kJsonBssidField, boot::kJsonNull));
    members.push_back(member(boot::kJsonChannelField, boot::kJsonNull));
    members.push_back(member(boot::kJsonRoamMovesField, "0"));
    members.push_back(member(boot::kJsonRoamErrorField, boot::kJsonNull));
    members.push_back(member(boot::kJsonBleField,
                             quoted(boot::kJsonBleNotStarted)));
    members.push_back(member(boot::kJsonBtField,
                             quoted(boot::kJsonBtNotStarted)));
}

/// Build information of the sample firmware.
// uses-cert: stamp GOLD B8F7-7B1A-E0B2-7691
boot::BuildInfo sampleBuild()
{
    return boot::BuildInfo{kSampleFirmware};
}

}  // namespace

/// Every field of the health card is present, in the card order.
// uses-cert: stamp GOLD 428B-64A0-1A99-E7C7
TEST(HealthRender, RendersEveryFieldOfTheCard)
{
    std::vector<std::string> members{
        member(boot::kJsonFirmwareField, quoted(kSampleFirmware)),
        member(boot::kJsonSlotField, std::to_string(kProductionSlot)),
        member(boot::kJsonSlotContentField,
               quoted(boot::kJsonContentProduction)),
        member(boot::kJsonUptimeField, std::to_string(kSampleUptimeMs)),
        member(boot::kJsonWifiField, boot::kJsonTrue),
        member(boot::kJsonHttpField, boot::kJsonTrue),
        member(boot::kJsonConfirmedField, boot::kJsonFalse),
        member(boot::kJsonHistoryWriteField, quoted(boot::kJsonHistoryOk)),
        member(boot::kJsonHistoryErrorField, boot::kJsonNull),
        member(boot::kJsonSafeSlotField, boot::kJsonTrue),
        member(boot::kJsonResetReasonField,
               quoted(boot::kJsonResetPowerOn)),
        member(boot::kJsonAbnormalCountField, "0"),
    };
    appendIdleRadio(members);
    const std::string expected = object(members);
    EXPECT_EQ(boot::renderHealth(healthyReport(), sampleBuild()), expected);
}

/// A failed write of the boot history is reported as failed.
// uses-cert: stamp GOLD C4DF-155B-A2EF-DF6E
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
// uses-cert: stamp GOLD C6A1-72AC-E417-19E2
TEST(HealthRender, ReportsRunningSafeSlot)
{
    boot::HealthReport report = healthyReport();
    report.slot.index = kSafeSlot;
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
// uses-cert: stamp GOLD F846-E9E9-5969-4C82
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
// uses-cert: stamp GOLD B208-4070-D5F9-5136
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

/// A confirmed image with no safe slot is shown as confirmed.
// uses-cert: stamp GOLD 8350-C6C2-5767-12B1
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
// uses-cert: stamp GOLD 7E61-1234-C75C-C684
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
// uses-cert: stamp GOLD 6A51-6257-74F0-1E6E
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
// uses-cert: stamp GOLD 2146-8696-5A90-3686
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
// uses-cert: stamp GOLD D7F6-2AFA-F9F2-BF4F
TEST(HealthRender, EscapesQuotesAndBackslashesInFirmwareName)
{
    const std::string json = boot::renderHealth(
        healthyReport(), boot::BuildInfo{kQuotedFirmware});
    EXPECT_NE(json.find(member(boot::kJsonFirmwareField,
                               R"("a\"b\\c")")),
              std::string::npos);
}

/// The joined node is reported with its signal, address and channel.
// uses-cert: stamp GOLD 871B-8DF5-6B9B-C230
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
// uses-cert: stamp GOLD D584-8216-2810-D129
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
// uses-cert: stamp GOLD 2BA4-A0C0-0E8A-85CC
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
// uses-cert: stamp GOLD 83D3-3D35-0AD2-D30C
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

/// Each state of the Bluetooth module is reported by its name.
// uses-cert: stamp GOLD 0E85-35BB-4183-B800
TEST(HealthRender, ReportsEachBtStatusByName)
{
    using boot::BtStatus;
    const auto expected = std::to_array<std::pair<BtStatus, const char*>>({
        {BtStatus::NotStarted, boot::kJsonBtNotStarted},
        {BtStatus::AnalogOff, boot::kJsonBtAnalogOff},
        {BtStatus::Resetting, boot::kJsonBtResetting},
        {BtStatus::WaitingModule, boot::kJsonBtWaitingModule},
        {BtStatus::Configuring, boot::kJsonBtConfiguring},
        {BtStatus::Ready, boot::kJsonBtReady},
        {BtStatus::NoAnswer, boot::kJsonBtNoAnswer},
        {BtStatus::SettingsNotPersisted, boot::kJsonBtSettingsNotPersisted},
        {BtStatus::SettingsRefused, boot::kJsonBtSettingsRefused},
        {BtStatus::Stopped, boot::kJsonBtStopped}});

    for (const auto& [status, name] : expected) {
        boot::HealthReport report = healthyReport();
        report.radio.bt = status;
        const std::string json = boot::renderHealth(report, sampleBuild());
        EXPECT_NE(json.find(member(boot::kJsonBtField, quoted(name))),
                  std::string::npos)
            << name;
    }
}

/// The Bluetooth module follows the BLE in the card.
// uses-cert: stamp GOLD DA20-4A3D-9432-5AFA
TEST(HealthRender, PutsBtAfterBle)
{
    const std::string json =
        boot::renderHealth(healthyReport(), sampleBuild());
    const std::size_t ble = json.find(quoted(boot::kJsonBleField));
    const std::size_t bt = json.find(quoted(boot::kJsonBtField));
    ASSERT_NE(ble, std::string::npos);
    ASSERT_NE(bt, std::string::npos);
    EXPECT_LT(ble, bt);
}
