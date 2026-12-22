// uses-cert: stamp-file GOLD CA31-A886-137B-43A8
/// @file
/// Fields of the health card, in the order the endpoint sends them.

#include "boot/health_render.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "boot/health_section.hpp"
#include "boot/health_section_constants.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "boot/wifi_state.hpp"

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

/// Names of the states of the BLE, in the order of BleStatus.
constexpr auto kBleNames = std::to_array<std::string_view>({
    kJsonBleNotStarted,
    kJsonBleNoPassword,
    kJsonBleRecordCorrupt,
    kJsonBleStoreUnreadable,
    kJsonBleTransportFailed,
    kJsonBleRunning,
    kJsonBleLocked,
    kJsonBleStopped,
});

/// Names of the Wi-Fi states, in the order of WifiState.
constexpr auto kWifiStateNames = std::to_array<std::string_view>({
    kJsonWifiStateConnected,
    kJsonWifiStateConnecting,
    kJsonWifiStateNoCredentials,
    kJsonWifiStateStackError,
});
static_assert(kWifiStateNames.size() ==
              std::to_underlying(WifiState::StackError) + 1);

/// Looks up a name in a table indexed by the value of an enum class.
template <typename Enum, std::size_t Count>
// uses-cert: stamp GOLD 76A2-9414-69BB-268C
std::string_view nameOf(const std::array<std::string_view, Count>& names,
                        Enum value) noexcept
{
    return names[static_cast<std::size_t>(std::to_underlying(value))];
}

/// Writes the identity of the firmware and of the running slot.
// uses-cert: stamp GOLD C5B9-3D52-A35B-B25E
void addIdentity(JsonObjectBuilder& json, const HealthReport& report,
                 const BuildInfo& build)
{
    json.addText(kJsonFirmwareField, build.firmware);
    json.addNumber(kJsonSlotField, report.slot.index.value());
    json.addText(kJsonSlotContentField,
                 nameOf(kContentNames, report.slot.content));
}

/// The Wi-Fi state of the report. A stack that did not start hides the
/// missing credentials, which hide the state of the link.
// uses-cert: stamp GOLD 66D7-CC3B-E7AE-FEAE
WifiState wifiStateOf(const HealthReport& report) noexcept
{
    if (report.radio.stack == NetworkStackStatus::Failed) {
        return WifiState::StackError;
    }
    if (report.radio.credentials == CredentialPresence::Missing) {
        return WifiState::NoCredentials;
    }
    return report.snapshot.wifiConnected ? WifiState::Connected
                                         : WifiState::Connecting;
}

/// Writes whether the station is connected, then the name of the state.
// uses-cert: stamp GOLD 0681-E161-CAD0-13FB
void addWifi(JsonObjectBuilder& json, const HealthReport& report)
{
    json.addLiteral(kJsonWifiField,
                    report.snapshot.wifiConnected ? kJsonTrue : kJsonFalse);
    json.addText(kJsonWifiStateField,
                 nameOf(kWifiStateNames, wifiStateOf(report)));
}

/// Writes the uptime and the state of the Wi-Fi and of the HTTP server.
// uses-cert: stamp GOLD CA6B-1C5E-CD04-792A
void addConnectivity(JsonObjectBuilder& json, const HealthReport& report)
{
    const HealthSnapshot& snapshot = report.snapshot;
    json.addNumber(kJsonUptimeField,
                   snapshot.uptime.fromOrigin().value());
    addWifi(json, report);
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

/// The address as lower-case hexadecimal bytes separated by colons.
// uses-cert: stamp GOLD CE87-CFE6-5E37-9529
std::string addressText(const Bssid& bssid)
{
    std::string text;
    for (const std::uint8_t byte : bssid) {
        if (!text.empty()) {
            text += kJsonAddressSeparator;
        }
        text += kJsonHexDigits[(byte >> kJsonNibbleBits) & kJsonNibbleMask];
        text += kJsonHexDigits[byte & kJsonNibbleMask];
    }
    return text;
}

/// Writes the signal, address and channel of the joined node, or null for
/// each when the station is not connected.
// uses-cert: stamp GOLD 04E3-0036-0D41-9563
void addLink(JsonObjectBuilder& json, const HealthReport& report)
{
    if (!report.radio.link.has_value()) {
        json.addLiteral(kJsonRssiField, kJsonNull);
        json.addLiteral(kJsonBssidField, kJsonNull);
        json.addLiteral(kJsonChannelField, kJsonNull);
        return;
    }
    const LinkInfo& link = *report.radio.link;
    json.addLiteral(kJsonRssiField, std::to_string(link.rssi.value()));
    json.addText(kJsonBssidField, addressText(link.bssid));
    json.addNumber(kJsonChannelField, link.channel);
}

/// Writes the moves made by the roaming and its last failure by name, or
/// null when nothing failed.
// uses-cert: stamp GOLD CF29-C42E-CEB1-E5CB
void addRoaming(JsonObjectBuilder& json, const HealthReport& report)
{
    const RoamStats& roam = report.radio.roam;
    json.addNumber(kJsonRoamMovesField, roam.moves);
    if (!roam.lastError.has_value()) {
        json.addLiteral(kJsonRoamErrorField, kJsonNull);
        return;
    }
    const bool scan = *roam.lastError == BootError::ScanFailed;
    json.addText(kJsonRoamErrorField,
                 scan ? kJsonScanFailed : kJsonRoamFailed);
}

/// The JSON literal of a chip state: true only for a verified boot.
// uses-cert: stamp GOLD 8E8E-B7C1-C9D5-14FB
std::string_view chipLiteral(ChipState state)
{
    return state == ChipState::Verified ? kJsonTrue : kJsonFalse;
}

/// The chips object, each real name followed by its legacy alias.
// uses-cert: stamp GOLD 3995-F05A-04E6-DD5A
std::string chipsText(const ChipStates& chips)
{
    JsonObjectBuilder json;
    json.addLiteral(kJsonChipSi4684, chipLiteral(chips.si4684));
    json.addLiteral(kJsonChipAdau1452, chipLiteral(chips.adau1452));
    json.addLiteral(kJsonChipAdau1701Alias, chipLiteral(chips.adau1452));
    json.addLiteral(kJsonChipBt1058, chipLiteral(chips.bt1058));
    json.addLiteral(kJsonChipBt1035Alias, chipLiteral(chips.bt1058));
    return json.str();
}

/// Writes every member of the health card.
// uses-cert: stamp GOLD B1E9-1C38-D91A-257B
void addCard(JsonObjectBuilder& json, const HealthReport& report,
             const BuildInfo& build)
{
    addIdentity(json, report, build);
    addConnectivity(json, report);
    addRecovery(json, report);
    addLink(json, report);
    addRoaming(json, report);
    json.addText(kJsonBleField, nameOf(kBleNames, report.radio.ble));
}

/// Writes the members the app requires.
// uses-cert: stamp GOLD 9CD7-558F-5CD0-3906
void addAppMembers(JsonObjectBuilder& json, const AppIdentity& identity)
{
    json.addText(kJsonStatusField, kJsonStatusOk);
    json.addText(kJsonFwField, firmwareText(identity.image));
    json.addText(kJsonSerialField, serialNumberText(identity.eui64));
    json.addText(kJsonEui64Field, eui64Text(identity.eui64));
    json.addLiteral(kJsonChipsField, chipsText(identity.chips));
}

/// The value of a section, or null when it cannot be written.
// uses-cert: stamp GOLD D738-7CFB-213B-5C4A
std::string sectionValue(const IHealthSection& section)
{
    std::optional<std::string> value = section.renderValue();
    if (!value.has_value() || value->empty() ||
        value->size() > kMaxHealthSectionBytes) {
        return kJsonNull;
    }
    return std::move(*value);
}

/// Writes the member of one section, as null when its value would take the
/// body past the limit once the reserved bytes are kept.
// uses-cert: stamp GOLD CF81-9ADF-D552-B2E9
void addSection(JsonObjectBuilder& json, const IHealthSection& section,
                std::size_t reserved)
{
    const std::string_view name = section.name();
    std::string value = sectionValue(section);
    const std::size_t member = quoteJsonText(name).size() +
                               sizeof(kJsonNameSeparator) - 1 +
                               sizeof(kJsonFieldSeparator) - 1 + value.size();
    if (json.size() + member + reserved > kMaxHealthBodyBytes) {
        value = kJsonNull;
    }
    json.addLiteral(name, value);
}

/// Writes one member for each section, keeping room for the later ones.
// uses-cert: stamp GOLD 5286-87E5-31EB-BB40
void addSections(JsonObjectBuilder& json, const HealthSections& sections)
{
    std::size_t later = sections.list().size();
    for (const IHealthSection* section : sections.list()) {
        --later;
        addSection(json, *section, later * kMaxHealthNullMemberBytes);
    }
}

}  // namespace

// uses-cert: stamp GOLD BB21-EEC0-CE8B-CEAC
std::string renderHealth(const HealthReport& report, const BuildInfo& build)
{
    return renderHealth(report, build, HealthSections{});
}

// uses-cert: stamp GOLD 5425-10C0-4C6E-2E87
std::string renderHealth(const HealthReport& report, const BuildInfo& build,
                         const AppIdentity& identity)
{
    return renderHealth(report, build, identity, HealthSections{});
}

// uses-cert: stamp GOLD 684E-126E-CDA9-BD3D
std::string renderHealth(const HealthReport& report, const BuildInfo& build,
                         const HealthSections& sections)
{
    JsonObjectBuilder json;
    addCard(json, report, build);
    addSections(json, sections);
    return json.str();
}

// uses-cert: stamp GOLD C3AA-005A-5D69-79C4
std::string renderHealth(const HealthReport& report, const BuildInfo& build,
                         const AppIdentity& identity,
                         const HealthSections& sections)
{
    JsonObjectBuilder json;
    addCard(json, report, build);
    addAppMembers(json, identity);
    addSections(json, sections);
    return json.str();
}

}  // namespace boot
