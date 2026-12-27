// uses-cert: stamp-file GOLD DCFB-EDC8-E34F-E0FB
/// @file
/// The "ship" member of the power member of the health card.
#include "power/ship_health.hpp"

#include <array>
#include <string_view>
#include <utility>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "power/health_text.hpp"

namespace power {

namespace {

/// Words of ShipReason, in its order.
constexpr auto kReasonWords =
    std::to_array<std::string_view>({"battery_critical", "storage"});
static_assert(kReasonWords.size() ==
                  std::to_underlying(ShipReason::Storage) + 1,
              "kReasonWords needs one word for every ShipReason");

/// Words of ShipState, in its order.
constexpr auto kStateWords = std::to_array<std::string_view>(
    {"idle", "tracing", "delaying", "armed", "waiting", "retrying",
     "refused", "cancelled"});
static_assert(kStateWords.size() ==
                  std::to_underlying(ShipState::Cancelled) + 1,
              "kStateWords needs one word for every ShipState");

/// Words of ShipStep, in its order.
constexpr auto kStepWords = std::to_array<std::string_view>(
    {"none", "read_input", "delay", "disable", "wait", "retry", "cancel"});
static_assert(kStepWords.size() == std::to_underlying(ShipStep::Cancel) + 1,
              "kStepWords needs one word for every ShipStep");

/// How the sequence of the trace ended: only a refusal or a cancel says
/// that the cut did not come.
// uses-cert: stamp GOLD D986-61C8-BB36-9736
std::string_view lastOf(ShipState state) noexcept
{
    if (state == ShipState::Refused) {
        return "battery_shutdown_refused";
    }
    if (state == ShipState::Cancelled) {
        return "cancelled";
    }
    return "battery_shutdown";
}

}  // namespace

// uses-cert: stamp GOLD 25BC-6F11-0A73-B8CF
std::string shipHealthText(const std::optional<ShutdownTrace>& trace)
{
    if (!trace.has_value()) {
        return std::string{boot::kJsonNull};
    }
    boot::JsonObjectBuilder json;
    json.addText("last", lastOf(trace->state));
    json.addText("reason", wordOf(kReasonWords, trace->reason));
    json.addText("state", wordOf(kStateWords, trace->state));
    json.addText("step", wordOf(kStepWords, trace->step));
    json.addText("reg09_before", hexOf(trace->before));
    json.addText("reg09_after", hexOf(trace->after));
    json.addText("vbus", wordOf(kSourceWords, trace->vbus));
    json.addNumber("since_s",
                   static_cast<std::uint64_t>(trace->sinceBoot.value()));
    return json.str();
}

}  // namespace power
