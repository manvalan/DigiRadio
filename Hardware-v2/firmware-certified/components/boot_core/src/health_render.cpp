// uses-cert: stamp-file GOLD 6B0B-B1B3-3FB2-1F83
/// @file
/// Fields of the health card, in the order the endpoint sends them.

#include "boot/health_render.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

#include "boot/health_section.hpp"
#include "boot/health_section_constants.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "boot/power_save_json_constants.hpp"
#include "boot/power_save_name.hpp"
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
    kJsonBleNoEventLoop,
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

/// Names of the origins of the network, in the order of CredentialOrigin.
constexpr auto kOriginNames = std::to_array<std::string_view>({
    kJsonOriginProduction,
    kJsonOriginSafeCopy,
});

/// Looks up a name in a table indexed by the value of an enum class.
template <typename Enum, std::size_t Count>
// uses-cert: stamp GOLD 29DC-23BF-C523-A128
std::string_view nameOf(const std::array<std::string_view, Count>& names,
                        Enum value) noexcept
{
    return names[static_cast<std::size_t>(std::to_underlying(value))];
}

/// Writes the identity of the firmware and of the running slot.
// uses-cert: stamp GOLD 2213-80B0-BC9A-9FBD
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
// uses-cert: stamp GOLD 2905-E9A7-458F-23BB
WifiState wifiStateOf(const HealthReport& report) noexcept
{
    if (report.radio.stack.status != NetworkStackStatus::Started) {
        return WifiState::StackError;
    }
    if (report.radio.credentials == CredentialPresence::Missing) {
        return WifiState::NoCredentials;
    }
    return report.snapshot.wifiConnected ? WifiState::Connected
                                         : WifiState::Connecting;
}

/// Writes where the joined network is stored, or null when it is not known.
// uses-cert: stamp GOLD 32F2-7696-AF40-7F63
void addOrigin(JsonObjectBuilder& json, const HealthReport& report)
{
    if (!report.radio.origin.has_value()) {
        json.addLiteral(kJsonWifiOriginField, kJsonNull);
        return;
    }
    json.addText(kJsonWifiOriginField,
                 nameOf(kOriginNames, *report.radio.origin));
}

/// Writes whether the station is connected, then the name of the state.
// uses-cert: stamp GOLD 7BD7-479C-0565-14F0
void addWifi(JsonObjectBuilder& json, const HealthReport& report)
{
    json.addLiteral(kJsonWifiField,
                    report.snapshot.wifiConnected ? kJsonTrue : kJsonFalse);
    json.addText(kJsonWifiStateField,
                 nameOf(kWifiStateNames, wifiStateOf(report)));
    addOrigin(json, report);
}

/// Writes the uptime and the state of the Wi-Fi and of the HTTP server.
// uses-cert: stamp GOLD BFCE-9F38-5023-76A6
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
// uses-cert: stamp GOLD 4B25-25F1-66AA-DA11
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
// uses-cert: stamp GOLD 1613-C44F-2EB7-4135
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
// uses-cert: stamp GOLD DE5D-C032-7DA7-CF7F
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
// uses-cert: stamp GOLD 90CF-D873-BC2D-29DB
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

/// Writes the signal, address and channel of the joined node and the sleep
/// the driver holds, or null for each when the station is not connected.
// uses-cert: stamp GOLD 84F3-BF39-1764-9F00
void addLink(JsonObjectBuilder& json, const HealthReport& report)
{
    if (!report.radio.link.has_value()) {
        json.addLiteral(kJsonRssiField, kJsonNull);
        json.addLiteral(kJsonBssidField, kJsonNull);
        json.addLiteral(kJsonChannelField, kJsonNull);
        json.addLiteral(kJsonPowerSaveField, kJsonNull);
        return;
    }
    const LinkInfo& link = *report.radio.link;
    json.addLiteral(kJsonRssiField, std::to_string(link.rssi.value()));
    json.addText(kJsonBssidField, addressText(link.bssid));
    json.addNumber(kJsonChannelField, link.channel);
    json.addText(kJsonPowerSaveField, powerSaveName(link.powerSave));
}

/// Writes the moves made by the roaming and its last failure by name, or
/// null when nothing failed.
// uses-cert: stamp GOLD 9E62-46D1-E1C1-D213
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
// uses-cert: stamp GOLD 04C1-7B72-DEB2-07B3
std::string_view chipLiteral(ChipState state)
{
    return state == ChipState::Verified ? kJsonTrue : kJsonFalse;
}

/// The chips object, each real name followed by its legacy alias.
// uses-cert: stamp GOLD 1D9B-53DE-4325-5C7C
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

/// Writes "network": the state of the stack, its failed starts, the
/// application server, the event loop and, with the stack down, why the
/// network checks did not run.
// uses-cert: stamp GOLD 7E92-7511-0FBE-05B3
void addNetwork(JsonObjectBuilder& json, const NetworkStackReport& stack)
{
    JsonObjectBuilder network;
    network.addText(kJsonStackField,
                    nameOf(kNetworkStackStatusNames, stack.status));
    network.addNumber(kJsonStackAttemptsField, stack.attempts.value());
    network.addText(kJsonAppServerField,
                    nameOf(kAppServerStatusNames, stack.appServer));
    network.addText(kJsonEventLoopField,
                    nameOf(kEventLoopStatusNames, stack.eventLoop));
    if (stack.status != NetworkStackStatus::Started) {
        network.addText(kJsonChecksNotRunField, kJsonStackDown);
    }
    json.addLiteral(kJsonNetworkField, network.str());
}

/// Writes every member of the health card.
// uses-cert: stamp GOLD E441-F332-5F7D-2553
void addCard(JsonObjectBuilder& json, const HealthReport& report,
             const BuildInfo& build)
{
    addIdentity(json, report, build);
    addConnectivity(json, report);
    addRecovery(json, report);
    addLink(json, report);
    addRoaming(json, report);
    json.addText(kJsonBleField, nameOf(kBleNames, report.radio.ble));
    addNetwork(json, report.radio.stack);
}

/// Writes the members the app requires.
// uses-cert: stamp GOLD 9013-9BDB-5011-1300
void addAppMembers(JsonObjectBuilder& json, const AppIdentity& identity)
{
    json.addText(kJsonStatusField, kJsonStatusOk);
    json.addText(kJsonFwField, firmwareText(identity.image));
    json.addText(kJsonSerialField, serialNumberText(identity.eui64));
    json.addText(kJsonEui64Field, eui64Text(identity.eui64));
    json.addLiteral(kJsonChipsField, chipsText(identity.chips));
}

/// Writes the member of one section, as null when its value would take the
/// body past the limit once the reserved bytes are kept.
// uses-cert: stamp GOLD 075D-D801-28F4-DC79
void addSection(JsonObjectBuilder& json, const IHealthSection& section,
                std::size_t reserved)
{
    const std::string_view name = section.name().text();
    std::string value = healthValueOrNull(section, kMaxHealthSectionBytes);
    const std::size_t member = quoteJsonText(name).size() +
                               sizeof(kJsonNameSeparator) - 1 +
                               sizeof(kJsonFieldSeparator) - 1 + value.size();
    if (json.size() + member + reserved > kMaxHealthBodyBytes) {
        value = kJsonNull;
    }
    json.addLiteral(name, value);
}

/// Writes one member for each section, keeping room for the later ones.
// uses-cert: stamp GOLD 7AB2-4AD9-0201-5EBB
void addSections(JsonObjectBuilder& json, const HealthSections& sections)
{
    std::size_t later = sections.list().size();
    for (const IHealthSection* section : sections.list()) {
        --later;
        addSection(json, *section, later * kMaxHealthNullMemberBytes);
    }
}

}  // namespace

// uses-cert: stamp GOLD BC50-103E-424A-C18B
std::string renderHealth(const HealthReport& report, const BuildInfo& build)
{
    return renderHealth(report, build, HealthSections{});
}

// uses-cert: stamp GOLD 60C1-A258-38AF-70C1
std::string renderHealth(const HealthReport& report, const BuildInfo& build,
                         const AppIdentity& identity)
{
    return renderHealth(report, build, identity, HealthSections{});
}

// uses-cert: stamp GOLD 6F1C-00B7-9EEA-4F03
std::string renderHealth(const HealthReport& report, const BuildInfo& build,
                         const HealthSections& sections)
{
    JsonObjectBuilder json;
    addCard(json, report, build);
    addSections(json, sections);
    return json.str();
}

// uses-cert: stamp GOLD FA6A-C81F-B766-D444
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
