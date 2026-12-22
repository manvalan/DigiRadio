// uses-cert: stamp-file GOLD 56C2-412E-B777-9B7E
/// @file
/// Members of the compact status, and the length of the longest one.

#include "ble_maint/compact_status.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <utility>

#include "ble_maint/compact_status_constants.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace ble_maint {

namespace {

/// Names of the reset kinds, in the order of ResetKind.
constexpr auto kResetNames = std::to_array<std::string_view>({
    boot::kJsonResetPowerOn,
    boot::kJsonResetSoftware,
    boot::kJsonResetExternal,
    boot::kJsonResetDeepSleep,
    boot::kJsonResetPanic,
    boot::kJsonResetWatchdog,
    boot::kJsonResetBrownout,
    boot::kJsonResetOther,
});

/// Names of the states of the BLE, in the order of BleStatus.
constexpr auto kBleNames = std::to_array<std::string_view>({
    boot::kJsonBleNotStarted,
    boot::kJsonBleNoPassword,
    boot::kJsonBleRecordCorrupt,
    boot::kJsonBleStoreUnreadable,
    boot::kJsonBleTransportFailed,
    boot::kJsonBleRunning,
    boot::kJsonBleLocked,
    boot::kJsonBleStopped,
});

/// Letters of the subsystems, in the order of SubsystemState.
constexpr auto kLetters = std::to_array<std::string_view>({
    kBleStatusLetterAbsent,
    kBleStatusLetterNotRun,
    kBleStatusLetterPassed,
    kBleStatusLetterFailed,
});

static_assert(kResetNames.size() ==
              std::to_underlying(boot::ResetKind::Other) + 1);
static_assert(kBleNames.size() ==
              std::to_underlying(boot::BleStatus::Stopped) + 1);
static_assert(kLetters.size() ==
              std::to_underlying(SubsystemState::Failed) + 1);

/// The name of the value in its table, or unknown when it has none.
template <typename Enum, std::size_t Count>
// uses-cert: stamp GOLD BC02-9716-E298-924B
std::string_view nameOf(const std::array<std::string_view, Count>& names,
                        Enum value) noexcept
{
    const auto index = static_cast<std::size_t>(std::to_underlying(value));
    return index < Count ? names[index]
                         : std::string_view(kBleStatusUnknownName);
}

/// Length of a text once quoted; no text here needs escaping.
// uses-cert: stamp GOLD 6C14-B36D-1A95-113E
constexpr std::size_t quotedBytes(std::size_t characters) noexcept
{
    return characters + 2;
}

/// Length of the longest name of the table, quoted.
template <std::size_t Count>
// uses-cert: stamp GOLD 589F-2589-46A3-5FC7
constexpr std::size_t longestOf(
    const std::array<std::string_view, Count>& names) noexcept
{
    std::size_t longest = std::string_view(kBleStatusUnknownName).size();
    for (const std::string_view name : names) {
        longest = std::max(longest, name.size());
    }
    return quotedBytes(longest);
}

/// Digits of the number in the JSON.
// uses-cert: stamp GOLD 6324-479D-D92B-B01C
constexpr std::size_t digitsOf(std::uint64_t value) noexcept
{
    std::size_t digits = 1;
    while (value >= kBleStatusDecimalBase) {
        value /= kBleStatusDecimalBase;
        ++digits;
    }
    return digits;
}

/// A member of the status: its name and the length of its longest value.
// uses-cert: stamp GOLD E0B3-7223-B022-6D53
struct Member {
    std::string_view key;
    std::size_t valueBytes;
};

/// Seconds of the longest uptime the clock can count.
constexpr auto kLargestUptime = core::truncateTo<core::s>(
    core::Delay<core::ms>{std::numeric_limits<std::int64_t>::max()});
constexpr std::size_t kSlotBytes =
    digitsOf(std::numeric_limits<std::uint8_t>::max());
/// The minus sign and the digits of the most negative signal.
constexpr std::size_t kRssiBytes = 1 + digitsOf(static_cast<std::uint32_t>(
    -int{std::numeric_limits<std::int8_t>::min()}));
constexpr std::size_t kFlagBytes =
    std::string_view(boot::kJsonFalse).size();
constexpr std::size_t kWifiBytes =
    quotedBytes(std::string_view(kBleStatusWifiOff).size());
constexpr std::size_t kLetterBytes = quotedBytes(1);

/// Every member renderCompactStatus writes.
constexpr auto kMembers = std::to_array<Member>({
    {kBleStatusFirmwareKey, quotedBytes(kBleStatusFirmwareChars)},
    {kBleStatusUptimeKey, digitsOf(kLargestUptime.value())},
    {kBleStatusSlotKey, kSlotBytes},
    {kBleStatusConfirmedKey, kFlagBytes},
    {kBleStatusResetKey, longestOf(kResetNames)},
    {kBleStatusWifiKey, kWifiBytes},
    {kBleStatusRssiKey, kRssiBytes},
    {kBleStatusBleKey, longestOf(kBleNames)},
    {kBleStatusAnalogKey, kLetterBytes},
    {kBleStatusDspKey, kLetterBytes},
    {kBleStatusRadioKey, kLetterBytes},
    {kBleStatusBtKey, kLetterBytes},
    {kBleStatusChargeKey, kLetterBytes},
});

/// The braces, then for each member its name, colon, value and comma; the
/// last comma is not written, so one brace takes its place.
// uses-cert: stamp GOLD 21AF-CFE6-4C43-1061
constexpr std::size_t worstBytes() noexcept
{
    std::size_t total = 1;
    for (const Member& member : kMembers) {
        total += quotedBytes(member.key.size()) + 1 + member.valueBytes + 1;
    }
    return total;
}

static_assert(worstBytes() <= kBleStatusMaxBytes,
              "the longest compact status must fit in a BLE answer");

/// True for printable ASCII that JSON writes as it is.
// uses-cert: stamp GOLD DC76-0607-DA93-EE3E
bool isPlain(char symbol) noexcept
{
    return symbol >= ' ' && symbol <= '~' && symbol != '"' && symbol != '\\';
}

/// The start of the firmware text, marked when it was cut.
// uses-cert: stamp GOLD FF9A-8D86-A2D5-32B6
std::string shortFirmware(std::string_view firmware)
{
    std::string text(firmware.substr(0, kBleStatusFirmwareChars));
    std::ranges::replace_if(
        text, [](char symbol) { return !isPlain(symbol); },
        kBleStatusReplacedChar);
    if (firmware.size() > kBleStatusFirmwareChars) {
        text.back() = kBleStatusTruncationMark;
    }
    return text;
}

/// Writes what runs: firmware, uptime, slot, confirmation and last reset.
// uses-cert: stamp GOLD D2FC-C16E-694E-B0C8
void addIdentity(boot::JsonObjectBuilder& json,
                 const boot::HealthReport& report, std::string_view firmware)
{
    json.addText(kBleStatusFirmwareKey, shortFirmware(firmware));
    const auto up = core::truncateTo<core::s>(
        report.snapshot.uptime.fromOrigin());
    json.addNumber(kBleStatusUptimeKey, up.value());
    json.addNumber(kBleStatusSlotKey, report.slot.index.value());
    json.addLiteral(kBleStatusConfirmedKey,
                    report.confirmed ? boot::kJsonTrue : boot::kJsonFalse);
    json.addText(kBleStatusResetKey, nameOf(kResetNames, report.reset));
}

/// Writes the Wi-Fi state, the signal and the state of the BLE.
// uses-cert: stamp GOLD 92D0-4BE2-7A42-E931
void addLinks(boot::JsonObjectBuilder& json, const boot::HealthReport& report)
{
    json.addText(kBleStatusWifiKey, report.snapshot.wifiConnected
                                        ? kBleStatusWifiOn
                                        : kBleStatusWifiOff);
    const auto& link = report.radio.link;
    json.addLiteral(kBleStatusRssiKey,
                    link ? std::to_string(link->rssi.value())
                         : std::string(boot::kJsonNull));
    json.addText(kBleStatusBleKey, nameOf(kBleNames, report.radio.ble));
}

/// Writes the letter of each subsystem.
// uses-cert: stamp GOLD 3756-CB8C-16EC-5729
void addSubsystems(boot::JsonObjectBuilder& json,
                   const SubsystemStates& states)
{
    json.addText(kBleStatusAnalogKey, nameOf(kLetters, states.analog));
    json.addText(kBleStatusDspKey, nameOf(kLetters, states.dsp));
    json.addText(kBleStatusRadioKey, nameOf(kLetters, states.radio));
    json.addText(kBleStatusBtKey, nameOf(kLetters, states.bt));
    json.addText(kBleStatusChargeKey, nameOf(kLetters, states.charge));
}

}  // namespace

// uses-cert: stamp GOLD A586-3A08-8386-59EA
std::string renderCompactStatus(const boot::HealthReport& report,
                                const CompactExtras& extras)
{
    boot::JsonObjectBuilder json;
    addIdentity(json, report, extras.firmware);
    addLinks(json, report);
    addSubsystems(json, extras.subsystems);
    return json.str();
}

// uses-cert: stamp GOLD 5306-5052-D8BE-F0D2
std::size_t compactStatusWorstBytes() noexcept
{
    return worstBytes();
}

}  // namespace ble_maint
