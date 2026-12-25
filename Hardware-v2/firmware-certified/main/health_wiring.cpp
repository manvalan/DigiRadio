// uses-cert: stamp-file GOLD 485E-6202-EE54-9AF1
/// @file
/// The list of the sections of the health card.

#include "health_wiring.hpp"

#include <array>
#include <tuple>

#include "wiring.hpp"

namespace firmware {

// uses-cert: stamp GOLD EAE4-15DF-8E81-199D
boot::HealthSections healthSections(const Foundations& base,
                                    const HealthMembers& members,
                                    const boot::IHealthSection& power)
{
    const auto list = std::to_array<const boot::IHealthSection*>(
        {&base.bluetooth.section, &base.confirmation.section,
         &members.recovery, &members.record, &members.radio.section,
         &members.fs, &members.apSection, &members.bound.services, &power,
         &base.maintenance.start.safeCopy.section, &members.bound.button});
    static_assert(std::tuple_size_v<decltype(list)> <=
                  boot::kMaxHealthSections);
    return boot::HealthSections::create(list).value_or(
        boot::HealthSections{});
}

}  // namespace firmware
