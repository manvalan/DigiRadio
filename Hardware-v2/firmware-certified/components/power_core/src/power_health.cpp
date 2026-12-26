// uses-cert: stamp-file GOLD 3BEF-D15A-3E33-4C30
/// @file
/// The JSON of the last power report.
#include "power/power_health.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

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

/// Words of OffCause, in its order.
constexpr auto kOffCauseWords = std::to_array<std::string_view>(
    {"none", "person", "idle", "battery_critical", "ota", "restart",
     "sleep", "battery_unmanaged"});
static_assert(kOffCauseWords.size() ==
                  std::to_underlying(power::OffCause::BatteryUnmanaged) + 1,
              "kOffCauseWords needs one word for every OffCause");

/// The word of a value, from the table in the order of its type.
template <typename Value, std::size_t Size>
// uses-cert: stamp GOLD 2FD7-6F4B-A4DD-DD6D
std::string_view wordOf(
    const std::array<std::string_view, Size>& words, Value value) noexcept
{
    return words[static_cast<std::size_t>(value)];
}

/// The byte as "0x" and two digits.
// uses-cert: stamp GOLD EB4A-6821-8858-1905
std::string hexOf(ChargerByte byte)
{
    std::string text{kHexPrefix};
    text += boot::kJsonHexDigits[byte.value() >> kHexDigitBits];
    text += boot::kJsonHexDigits[byte.value() & kLowDigitMask];
    return text;
}

/// The declaration, the charge and why it is held.
// uses-cert: stamp GOLD C145-28DD-DE58-775F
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
// uses-cert: stamp GOLD A984-1314-EBD4-B79F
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
// uses-cert: stamp GOLD 4811-007E-8AA5-EE0D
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
// uses-cert: stamp GOLD D984-C4A1-7078-3356
void addBattery(boot::JsonObjectBuilder& json, BatteryState state)
{
    json.addText("battery", wordOf(kBatteryWords, state));
    json.addText("analog_held",
                 state == BatteryState::Critical ? "yes" : "no");
}

/// A full charge in percent with one decimal, truncated.
// uses-cert: stamp GOLD B5CE-6EB8-A0FB-1079
std::string percentOf(const FullCharge& full)
{
    const std::int64_t tenths = std::int64_t{full.soc().value()} *
        kTenthsPerPercent / kSocStepsPerPercent;
    return std::to_string(tenths / kTenthsPerPercent) + '.' +
        std::to_string(tenths % kTenthsPerPercent);
}

/// The charge voltage limit read back and the recorded full charge; null
/// for what is not known.
// uses-cert: stamp GOLD 6F26-3ED5-651F-D1F9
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
// uses-cert: stamp GOLD 866B-6DC0-D6F2-DB1B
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

/// Where the listening stands, and why it last went off.
// uses-cert: stamp GOLD 1EAF-AEEA-D253-8BAB
void addListening(boot::JsonObjectBuilder& json, const ListeningView& view)
{
    json.addText("listening", wordOf(kListeningWords, view.state));
    if (view.idleOffIn.has_value()) {
        json.addNumber("idle_off_in_s",
                       static_cast<std::uint64_t>(
                           core::truncateTo<core::s>(*view.idleOffIn)
                               .value()));
    } else {
        json.addLiteral("idle_off_in_s", boot::kJsonNull);
    }
    json.addText("last_off", wordOf(kOffCauseWords, view.lastOff));
}

/// The three listening members; null while no view is bound.
// uses-cert: stamp GOLD 2AFB-DE97-9D79-F1F0
void addListeningOf(boot::JsonObjectBuilder& json,
                    const IListeningView* listening,
                    const core::IMonotonicClock* clock)
{
    if (listening == nullptr || clock == nullptr) {
        json.addLiteral("listening", boot::kJsonNull);
        json.addLiteral("idle_off_in_s", boot::kJsonNull);
        json.addLiteral("last_off", boot::kJsonNull);
        return;
    }
    addListening(json, listening->view(clock->now()));
}

}  // namespace

// uses-cert: stamp GOLD 45AD-3BD7-254D-37D0
boot::SectionName PowerHealth::name() const
{
    return boot::SectionName::fixed(kPowerSectionName);
}

// uses-cert: stamp GOLD 8DAF-7808-AF72-42D9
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
    addListeningOf(json, listening_, clock_);
    return boot::sectionValueOrNone(json.str());
}

// uses-cert: stamp GOLD 2A8B-67E8-315A-1C19
PowerStatusCell& PowerHealth::cell() noexcept
{
    return cell_;
}

// uses-cert: stamp GOLD 54D3-4075-BD9B-15A7
void PowerHealth::bindPreference(const IAnalogPreference& preference) noexcept
{
    preference_ = &preference;
}

// uses-cert: stamp GOLD 3579-5CCD-140D-797F
void PowerHealth::bindListening(const IListeningView& view,
                                const core::IMonotonicClock& clock) noexcept
{
    listening_ = &view;
    clock_ = &clock;
}

}  // namespace power
