// uses-cert: stamp-file GOLD B45C-FDDE-CE3F-445C
/// @file
/// Fields of the health card, in the order the endpoint sends them.

#include "boot/health_render.hpp"

#include <array>
#include <cstddef>
#include <string_view>
#include <utility>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

namespace {

/// Names of the slot contents, in the order of SlotContent.
constexpr auto kContentNames = std::to_array<std::string_view>({
    kJsonContentEmpty,
    kJsonContentProduction,
    kJsonContentSafe,
});

/// Names of the history outcomes, in the order of HistoryHealth.
constexpr auto kHistoryNames = std::to_array<std::string_view>({
    kJsonHistoryOk,
    kJsonHistoryFailed,
});

/// Names of the history errors, in the order of HistoryError.
constexpr auto kHistoryErrorNames = std::to_array<std::string_view>({
    kJsonHistoryReadFailed,
    kJsonHistoryWriteFailed,
});

/// Names of the reset kinds, in the order of ResetKind.
constexpr auto kResetNames = std::to_array<std::string_view>({
    kJsonResetPowerOn,
    kJsonResetSoftware,
    kJsonResetExternal,
    kJsonResetDeepSleep,
    kJsonResetPanic,
    kJsonResetWatchdog,
    kJsonResetBrownout,
    kJsonResetOther,
});

/// Looks up a name in a table indexed by the value of an enum class.
template <typename Enum, std::size_t Count>
// uses-cert: stamp GOLD 76A2-9414-69BB-268C
std::string_view nameOf(const std::array<std::string_view, Count>& names,
                        Enum value) noexcept
{
    return names[static_cast<std::size_t>(std::to_underlying(value))];
}

/// Writes the identity of the firmware and of the running slot.
// uses-cert: stamp GOLD 4F72-6715-13FE-8A2C
void addIdentity(JsonObjectBuilder& json, const HealthReport& report,
                 const BuildInfo& build)
{
    json.addText(kJsonFirmwareField, build.firmware);
    json.addNumber(kJsonSlotField, report.slot.index);
    json.addText(kJsonSlotContentField,
                 nameOf(kContentNames, report.slot.content));
}

/// Writes the uptime and the state of the Wi-Fi and of the HTTP server.
// uses-cert: stamp GOLD 5EF5-7DED-6F0B-B83B
void addConnectivity(JsonObjectBuilder& json, const HealthReport& report)
{
    const HealthSnapshot& snapshot = report.snapshot;
    json.addNumber(kJsonUptimeField, snapshot.uptimeMs);
    json.addLiteral(kJsonWifiField,
                    snapshot.wifiConnected ? kJsonTrue : kJsonFalse);
    json.addLiteral(kJsonHttpField,
                    snapshot.httpResponding ? kJsonTrue : kJsonFalse);
}

/// Writes the failure of the boot history by name, or null when no access
/// of the history failed in this boot.
// uses-cert: stamp GOLD 9171-E929-7230-53A6
void addHistoryError(JsonObjectBuilder& json, const HealthReport& report)
{
    if (!report.historyError.has_value()) {
        json.addLiteral(kJsonHistoryErrorField, kJsonNull);
        return;
    }
    json.addText(kJsonHistoryErrorField,
                 nameOf(kHistoryErrorNames, *report.historyError));
}

/// Writes the abnormal-reset count, or null when the counter is unreadable:
/// a made-up count would hide the fault from whoever reads the card.
// uses-cert: stamp GOLD 97F6-B455-DA3E-E5AC
void addAbnormalCount(JsonObjectBuilder& json, const HealthReport& report)
{
    if (!report.abnormalCount.has_value()) {
        json.addLiteral(kJsonAbnormalCountField, kJsonNull);
        return;
    }
    json.addNumber(kJsonAbnormalCountField, *report.abnormalCount);
}

/// Writes what the boot guard knows: confirmation, history, safe image and
/// the reset that started this boot.
// uses-cert: stamp GOLD 76B0-A25E-BAC2-E615
void addRecovery(JsonObjectBuilder& json, const HealthReport& report)
{
    json.addLiteral(kJsonConfirmedField,
                    report.confirmed ? kJsonTrue : kJsonFalse);
    json.addText(kJsonHistoryWriteField,
                 nameOf(kHistoryNames, report.snapshot.historyWrite));
    addHistoryError(json, report);
    json.addLiteral(kJsonSafeSlotField,
                    report.slot.safeAvailable ? kJsonTrue : kJsonFalse);
    json.addText(kJsonResetReasonField, nameOf(kResetNames, report.reset));
    addAbnormalCount(json, report);
}

}  // namespace

// uses-cert: stamp GOLD 57F0-83DB-F69E-21C2
std::string renderHealth(const HealthReport& report, const BuildInfo& build)
{
    JsonObjectBuilder json;
    addIdentity(json, report, build);
    addConnectivity(json, report);
    addRecovery(json, report);
    return json.str();
}

}  // namespace boot
