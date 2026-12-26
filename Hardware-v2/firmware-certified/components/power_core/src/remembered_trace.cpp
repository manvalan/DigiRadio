// uses-cert: stamp-file GOLD FFFF-563E-B028-03CA
/// @file
/// The shutdown trace kept in memory in front of its store.
#include "power/remembered_trace.hpp"

#include <bit>

#include "power/ship_mode.hpp"

namespace power {

static_assert(sizeof(ShutdownTraceBlob) == sizeof(std::uint64_t),
              "a trace must fit one atomic word");

// uses-cert: stamp GOLD 93AA-DF93-ED57-F789
void RememberedTrace::prime()
{
    remember(store_.last());
}

// uses-cert: stamp GOLD 76A2-937B-D06F-E02C
platform::PlatformStatus RememberedTrace::record(const ShutdownTrace& trace)
{
    const platform::PlatformStatus kept = store_.record(trace);
    if (kept.has_value()) {
        remember(trace);
    }
    return kept;
}

// uses-cert: stamp GOLD 31AD-3E60-3BE5-A341
std::optional<ShutdownTrace> RememberedTrace::last() const
{
    return decodeTrace(std::bit_cast<ShutdownTraceBlob>(
        bytes_.load(std::memory_order_acquire)));
}

// uses-cert: stamp GOLD E90E-1830-6AE4-6897
void RememberedTrace::remember(
    const std::optional<ShutdownTrace>& trace) noexcept
{
    if (!trace.has_value()) {
        return;
    }
    bytes_.store(std::bit_cast<std::uint64_t>(encodeTrace(*trace)),
                 std::memory_order_release);
}

}  // namespace power
