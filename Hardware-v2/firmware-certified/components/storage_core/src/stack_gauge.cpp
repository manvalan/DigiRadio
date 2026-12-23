// uses-cert: stamp-file GOLD 49D6-337B-5F5E-3FC6
/// @file
/// Stack marks of the tasks.
#include "storage/stack_gauge.hpp"

namespace storage {

// uses-cert: stamp GOLD AFFE-C1EC-32F5-2266
void StackMark::sample(const IStackGauge& gauge)
{
    free_.store(static_cast<std::uint32_t>(gauge.ownLeastFree().value()));
}

// uses-cert: stamp GOLD 4D6D-7569-E334-FA51
std::optional<core::Size<core::bytes>> StackMark::read() const
{
    const std::uint32_t free = free_.load();
    if (free == kNone) {
        return std::nullopt;
    }
    return core::Size<core::bytes>{free};
}

// uses-cert: stamp GOLD 348C-0B8A-0C8F-4D98
void StackSampledWork::tick(core::Instant<core::ms> now)
{
    work_.tick(now);
    mark_.sample(gauge_);
}

}  // namespace storage
