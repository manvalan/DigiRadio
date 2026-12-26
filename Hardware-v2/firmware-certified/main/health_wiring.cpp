// uses-cert: stamp-file GOLD 37E1-B108-D003-C918
/// @file
/// The list of the sections of the health card.

#include "health_wiring.hpp"

#include <array>
#include <tuple>

#include "wiring.hpp"

namespace firmware {

// uses-cert: stamp GOLD E36D-47B9-780E-5150
boot::HealthSections healthSections(const Foundations& base,
                                    const HealthMembers& members,
                                    const boot::IHealthSection& power)
{
    const auto list = std::to_array<const boot::IHealthSection*>(
        {&base.bluetooth.section, &base.confirmation.section,
         &members.recovery, &members.record, &members.radio.section,
         &members.fs, &members.apSection, &members.bound.services, &power,
         &base.maintenance.start.safeCopy.section, &members.bound.button,
         &base.maintenance.stores.access});
    static_assert(std::tuple_size_v<decltype(list)> <=
                  boot::kMaxHealthSections);
    return boot::HealthSections::create(list).value_or(
        boot::HealthSections{});
}

}  // namespace firmware
