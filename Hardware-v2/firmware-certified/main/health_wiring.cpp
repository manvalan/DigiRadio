// uses-cert: stamp-file GOLD FF29-314B-710D-3F0F
/// @file
/// The list of the sections of the health card.

#include "health_wiring.hpp"

#include <array>
#include <tuple>

#include "wiring.hpp"

namespace firmware {

// uses-cert: stamp GOLD 52B4-8A20-61FC-1053
boot::HealthSections healthSections(const Foundations& base,
                                    const HealthMembers& members,
                                    const boot::IHealthSection& power)
{
    const auto list = std::to_array<const boot::IHealthSection*>(
        {&base.bluetooth.section, &base.confirmation.section,
         &members.recovery, &members.record, &members.radio.section,
         &members.fs, &members.apSection, &members.bound.services, &power,
         &base.maintenance.start.safeCopy.section, &members.bound.button,
         &base.maintenance.stores.access, &members.bound.dsp});
    static_assert(std::tuple_size_v<decltype(list)> <=
                  boot::kMaxHealthSections);
    return boot::HealthSections::create(list).value_or(
        boot::HealthSections{});
}

}  // namespace firmware
