// uses-cert: stamp-file GOLD 99E5-69ED-8FE8-1DF4
/// @file
/// Names of the sleeps of the Wi-Fi station, in the order of the enum.

#include "boot/power_save_name.hpp"

#include <array>
#include <cstddef>
#include <string_view>
#include <utility>

#include "boot/power_save_json_constants.hpp"

namespace boot {

namespace {

/// Names of the sleeps, in the order of StationPowerSave.
constexpr auto kPowerSaveNames = std::to_array<std::string_view>({
    kJsonPowerSaveNone,
    kJsonPowerSaveMinModem,
    kJsonPowerSaveMaxModem,
});
static_assert(kPowerSaveNames.size() ==
              std::to_underlying(StationPowerSave::MaxModem) + 1);

}  // namespace

// uses-cert: stamp GOLD 1118-4492-5988-8F66
std::string_view powerSaveName(StationPowerSave mode) noexcept
{
    return kPowerSaveNames[static_cast<std::size_t>(
        std::to_underlying(mode))];
}

}  // namespace boot
