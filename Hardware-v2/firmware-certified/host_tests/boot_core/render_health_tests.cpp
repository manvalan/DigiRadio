// uses-cert: stamp-file GOLD 06F4-670A-DF08-29D4
/// @file
/// Host tests of the JSON rendering of the health report.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/health_render.hpp"
#include "boot/health_report.hpp"
#include "boot/json_constants.hpp"
#include "boot/reset_history.hpp"
#include "boot/slot_info.hpp"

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

/// Build information of the sample firmware.
// uses-cert: stamp GOLD B8F7-7B1A-E0B2-7691
boot::BuildInfo sampleBuild()
{
    return boot::BuildInfo{kSampleFirmware};
}

}  // namespace

/// Every field of the health card is present, in the card order.
// uses-cert: stamp GOLD 3B21-7405-55C4-D127
TEST(HealthRender, RendersEveryFieldOfTheCard)
{
    const std::string expected = object({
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
    });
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
