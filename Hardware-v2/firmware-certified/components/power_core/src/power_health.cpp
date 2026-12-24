// uses-cert: stamp-file GOLD D7B3-36F3-5980-387A
/// @file
/// The JSON of the last power report.
#include "power/power_health.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "power/gauge_constants.hpp"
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

/// A full charge in percent with one decimal, truncated.
// uses-cert: stamp GOLD 128B-AE9B-9769-5CEA
std::string percentOf(const FullCharge& full)
{
    const std::int64_t tenths = std::int64_t{full.soc().value()} *
        kTenthsPerPercent / kSocStepsPerPercent;
    return std::to_string(tenths / kTenthsPerPercent) + '.' +
        std::to_string(tenths % kTenthsPerPercent);
}

/// The charge voltage limit read back and the recorded full charge; null
/// for what is not known.
// uses-cert: stamp GOLD 9E2F-3547-F95F-9653
void addCeiling(boot::JsonObjectBuilder& json, const PowerReport& report)
{
    if (report.charge.chargeLimit.has_value()) {
        json.addNumber("charge_limit_mv", static_cast<std::uint64_t>(
                           report.charge.chargeLimit->value()));
    } else {
        json.addLiteral("charge_limit_mv", boot::kJsonNull);
    }
    if (report.full.has_value()) {
        json.addLiteral("full_soc", percentOf(*report.full));
    } else {
        json.addLiteral("full_soc", boot::kJsonNull);
    }
}

/// The stored automatic power-on; null while no preference is bound.
// uses-cert: stamp GOLD 4DC4-9D30-1B4B-AFB0
void addPreference(boot::JsonObjectBuilder& json,
                   const IAnalogPreference* preference)
{
    if (preference == nullptr) {
        json.addLiteral("analog_auto", boot::kJsonNull);
        return;
    }
    const bool on = preference->current() == AutoPreference::On;
    json.addText("analog_auto", on ? "on" : "off");
}

}  // namespace

// uses-cert: stamp GOLD D335-4643-03CF-66C7
boot::SectionName PowerHealth::name() const
{
    return boot::SectionName::fixed(kPowerSectionName);
}

// uses-cert: stamp GOLD C5F7-CF49-B767-7FDB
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
    addCeiling(json, *report);
    addPreference(json, preference_);
    return boot::sectionValueOrNone(json.str());
}

// uses-cert: stamp GOLD 95ED-5C62-C34B-2EAA
PowerStatusCell& PowerHealth::cell() noexcept
{
    return cell_;
}

// uses-cert: stamp GOLD D580-E54C-5AA7-5825
void PowerHealth::bindPreference(const IAnalogPreference& preference) noexcept
{
    preference_ = &preference;
}

}  // namespace power
