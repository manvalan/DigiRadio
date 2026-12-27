// uses-cert: stamp-file GOLD BF16-46B7-49B6-6C80
/// @file
/// The words of the sleep in the health card.
#include "power/sleep_health.hpp"

namespace power {

// uses-cert: stamp GOLD 6800-6278-0505-C419
SleepHealth::SleepHealth(const ISleepView& view,
                         const ISleepRecord& record) noexcept
    : view_{view}, record_{record}
{
}

// uses-cert: stamp GOLD B118-F0E5-D7F4-DCD7
void SleepHealth::write(boot::JsonObjectBuilder& json) const
{
    static_cast<void>(json);
}

}  // namespace power
