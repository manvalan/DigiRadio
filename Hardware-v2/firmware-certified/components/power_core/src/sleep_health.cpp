// uses-cert: stamp-file GOLD 355B-5C91-020C-F85B
/// @file
/// The words of the sleep in the health card.
#include "power/sleep_health.hpp"

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>

#include "boot/json_constants.hpp"

namespace power {

namespace {

/// Words of SleepShown, in its order.
constexpr auto kShownWords =
    std::to_array<std::string_view>({"announced", "stopping"});

/// Words of SleepRefusal, in its order.
constexpr auto kRefusalWords = std::to_array<std::string_view>(
    {"trial_image", "ota_in_progress", "storage_busy", "battery_critical",
     "alert_stuck", "alarm_soon", "still_stopping", "ship_mode"});

/// Words of SleepReturn, in its order.
constexpr auto kReturnWords = std::to_array<std::string_view>(
    {"sleep", "sleep_prepare_failed", "sleep_battery_critical"});

static_assert(kReturnWords.size() ==
                  static_cast<std::size_t>(kLastSleepReturn) + 1,
              "one word for each reason of the return");

/// The member with the word of the value, null without one.
template <typename Value, std::size_t Size>
// uses-cert: stamp GOLD 658C-A122-2243-5AC3
void addWordOf(boot::JsonObjectBuilder& json, std::string_view name,
               const std::array<std::string_view, Size>& words,
               const std::optional<Value>& value)
{
    if (!value) {
        json.addLiteral(name, boot::kJsonNull);
        return;
    }
    json.addText(name, words[static_cast<std::size_t>(*value)]);
}

}  // namespace

// uses-cert: stamp GOLD 6800-6278-0505-C419
SleepHealth::SleepHealth(const ISleepView& view,
                         const ISleepRecord& record) noexcept
    : view_{view}, record_{record}
{
}

// uses-cert: stamp GOLD FB35-8DC2-BD15-AB87
void SleepHealth::write(boot::JsonObjectBuilder& json) const
{
    const SleepView view = view_.sleepView();
    addWordOf(json, "sleep", kShownWords, view.shown);
    addWordOf(json, "sleep_refused", kRefusalWords, view.refused);
    addWordOf(json, "sleep_return", kReturnWords, record_.lastReturn());
}

}  // namespace power
