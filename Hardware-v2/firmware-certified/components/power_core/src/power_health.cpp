// uses-cert: stamp-file GOLD 02FB-40B9-0295-8ED6
/// @file
/// The JSON of the last power report.
#include "power/power_health.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "power/max17048_registers.hpp"
#include "power/power_health_constants.hpp"

namespace power {

namespace {

/// Words of BatteryFitted, in its order.
constexpr auto kFittedWords =
    std::to_array<std::string_view>({"no", "yes"});

/// Words of ChargeState, in its order.
constexpr auto kChargeWords =
    std::to_array<std::string_view>({"off", "on", "unknown"});

/// Words of ChargeHoldReason, in its order.
constexpr auto kHoldWords = std::to_array<std::string_view>(
    {"none", "not_identified", "unsafe_session", "not_fitted", "fault",
     "fault_cooling", "temperature", "full"});

/// Words of GaugePresence, in its order.
constexpr auto kGaugeWords =
    std::to_array<std::string_view>({"unknown", "present", "absent"});

/// Words of BatteryState, in its order.
constexpr auto kBatteryWords = std::to_array<std::string_view>(
    {"unknown", "normal", "low", "critical"});

/// Words of ShutdownCause, in its order.
constexpr auto kShutdownWords = std::to_array<std::string_view>(
    {"none", "battery_critical", "storage"});

/// Words of VbusPresence, in its order.
constexpr auto kSourceWords =
    std::to_array<std::string_view>({"none", "usb"});

/// The word of a value, from the table in the order of its type.
template <typename Value, std::size_t Size>
// uses-cert: stamp GOLD BDA9-277D-97EB-8340
std::string_view wordOf(
    const std::array<std::string_view, Size>& words, Value value) noexcept
{
    return words[static_cast<std::size_t>(value)];
}

/// The byte as "0x" and two digits.
// uses-cert: stamp GOLD FF7D-410E-57CF-853A
std::string hexOf(ChargerByte byte)
{
    std::string text{kHexPrefix};
    text += boot::kJsonHexDigits[byte.value() >> kHexDigitBits];
    text += boot::kJsonHexDigits[byte.value() & kLowDigitMask];
    return text;
}

/// The declaration, the charge and why it is held.
// uses-cert: stamp GOLD 87F6-D5C5-21D2-B19A
void addCharge(boot::JsonObjectBuilder& json, const PowerReport& report)
{
    json.addText("battery_fitted",
                 wordOf(kFittedWords, report.status.battery));
    json.addText("charge", wordOf(kChargeWords, report.charge.state));
    json.addText("hold_reason", wordOf(kHoldWords, report.charge.reason));
    json.addNumber("reapplied", static_cast<std::uint64_t>(
                                    report.charge.reapplied.value()));
}

/// The present faults and the input; null for what was not read.
// uses-cert: stamp GOLD FEE7-502B-4364-96DB
void addCharger(boot::JsonObjectBuilder& json,
                const std::optional<ChargerReading>& reading)
{
    if (!reading.has_value()) {
        json.addLiteral("faults", boot::kJsonNull);
        json.addLiteral("source", boot::kJsonNull);
        return;
    }
    json.addText("faults", hexOf(reading->status.faults.present.raw()));
    if (!reading->vbus.has_value()) {
        json.addLiteral("source", boot::kJsonNull);
        return;
    }
    json.addText("source", wordOf(kSourceWords, *reading->vbus));
}

/// Charge and voltage of the cell; null without a gauge that was read.
// uses-cert: stamp GOLD C3C0-614E-7E40-6CFD
void addLevel(boot::JsonObjectBuilder& json,
              const std::optional<BatteryLevel>& level)
{
    if (!level.has_value()) {
        json.addLiteral("soc", boot::kJsonNull);
        json.addLiteral("cell_mv", boot::kJsonNull);
        return;
    }
    json.addNumber("soc",
                   level->charge.value() >> kGaugeHighByteShift);
    json.addNumber("cell_mv",
                   static_cast<std::uint64_t>(level->voltage.value()));
}

/// The low battery, and whether it holds the analog domain off.
// uses-cert: stamp GOLD 51E8-A125-1589-84F6
void addBattery(boot::JsonObjectBuilder& json, BatteryState state)
{
    json.addText("battery", wordOf(kBatteryWords, state));
    json.addText("analog_held",
                 state == BatteryState::Critical ? "yes" : "no");
}

}  // namespace

// uses-cert: stamp GOLD BE45-F536-52A7-C91C
boot::SectionName PowerHealth::name() const
{
    return boot::SectionName::fixed(kPowerSectionName);
}

// uses-cert: stamp GOLD F6F9-9F8C-0F0D-DF7C
std::optional<boot::SectionValue> PowerHealth::renderValue() const
{
    const auto report = cell_.report();
    if (!report.has_value()) {
        return std::nullopt;
    }
    boot::JsonObjectBuilder json;
    addCharge(json, *report);
    addCharger(json, report->status.reading);
    addLevel(json, report->status.level);
    json.addText("gauge", wordOf(kGaugeWords, report->status.gauge));
    addBattery(json, report->battery);
    json.addText("last_shutdown",
                 wordOf(kShutdownWords, lastShutdown_.load()));
    return boot::sectionValueOrNone(json.str());
}

// uses-cert: stamp GOLD FEAE-8AEF-1DD6-2F5D
PowerStatusCell& PowerHealth::cell() noexcept
{
    return cell_;
}

// uses-cert: stamp GOLD 59F6-34CD-D82B-891E
void PowerHealth::noteLastShutdown(ShutdownCause cause) noexcept
{
    lastShutdown_ = cause;
}

}  // namespace power
