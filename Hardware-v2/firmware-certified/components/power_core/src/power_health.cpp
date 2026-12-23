// uses-cert: stamp-file GOLD E2BB-00C3-B948-AEBA
/// @file
/// The JSON of the power snapshot.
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
    {"none", "unsafe_session", "not_fitted", "fault", "fault_cooling"});

/// Words of GaugePresence, in its order.
constexpr auto kGaugeWords =
    std::to_array<std::string_view>({"unknown", "present", "absent"});

/// Words of InputSource, in its order.
constexpr auto kSourceWords = std::to_array<std::string_view>(
    {"none", "usb_host", "adapter", "otg", "unknown"});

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
// uses-cert: stamp GOLD 4994-716A-F68C-66F7
void addCharge(boot::JsonObjectBuilder& json, const ChargeDecision& charge)
{
    json.addText("battery_fitted", wordOf(kFittedWords, charge.battery));
    json.addText("charge", wordOf(kChargeWords, charge.state));
    json.addText("hold_reason", wordOf(kHoldWords, charge.reason));
}

/// The present faults of the charger; null when it was not read.
// uses-cert: stamp GOLD D4A0-B2CA-F556-D872
void addFaults(boot::JsonObjectBuilder& json, const PowerStatus& status)
{
    if (!status.chargerFaults.has_value()) {
        json.addLiteral("faults", boot::kJsonNull);
        return;
    }
    json.addText("faults", hexOf(status.chargerFaults->present.raw()));
}

/// Charge and voltage of the cell; null without a gauge that was read.
// uses-cert: stamp GOLD 8F31-5787-FFBA-18E9
void addLevel(boot::JsonObjectBuilder& json,
              const std::optional<BatteryLevel>& level)
{
    if (!level.has_value()) {
        json.addLiteral("soc", boot::kJsonNull);
        json.addLiteral("cell_mv", boot::kJsonNull);
        return;
    }
    json.addNumber("soc", level->charge.value() / kSocStepsPerPercent);
    json.addNumber("cell_mv",
                   static_cast<std::uint64_t>(level->voltage.value()));
}

}  // namespace

// uses-cert: stamp GOLD 92EA-62BA-52D3-A25E
boot::SectionName PowerHealth::name() const
{
    return boot::SectionName::fixed(kPowerSectionName);
}

// uses-cert: stamp GOLD 278B-E442-1318-DADF
std::optional<boot::SectionValue> PowerHealth::renderValue() const
{
    const auto latest = cell_.snapshot();
    if (!latest.has_value()) {
        return std::nullopt;
    }
    boot::JsonObjectBuilder json;
    addCharge(json, latest->charge);
    addFaults(json, latest->status);
    json.addText("source", wordOf(kSourceWords, latest->status.source));
    addLevel(json, latest->status.level);
    json.addText("gauge", wordOf(kGaugeWords, latest->status.gauge));
    return boot::sectionValueOrNone(json.str());
}

// uses-cert: stamp GOLD F867-5AA5-2995-ECCE
PowerSnapshotCell& PowerHealth::cell() noexcept
{
    return cell_;
}

}  // namespace power
