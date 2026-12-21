// uses-cert: stamp-file GOLD 2BBE-7017-757F-C2A5
/// @file
/// Tick rounding.

#include "storage_shell/delay_ticks.hpp"

#include <algorithm>
#include <limits>

#include "storage_shell/storage_shell_constants.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD 8AD5-8944-76BE-CA15
std::uint32_t delayTicks(std::uint32_t ms, std::uint32_t tickRateHz) noexcept
{
    const std::uint64_t scaled = std::uint64_t{ms} * tickRateHz;
    const std::uint64_t ticks =
        (scaled + kMillisPerSecond - 1) / kMillisPerSecond;
    const std::uint64_t most = std::numeric_limits<std::uint32_t>::max();
    return static_cast<std::uint32_t>(
        std::clamp(ticks, std::uint64_t{1}, most));
}

}  // namespace storage_shell
