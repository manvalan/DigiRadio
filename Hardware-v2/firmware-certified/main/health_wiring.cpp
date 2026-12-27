// uses-cert: stamp-file GOLD AAA7-1D6C-F3E4-CD76
/// @file
/// The list of the sections of the health card.

#include "health_wiring.hpp"

#include <array>
#include <tuple>

#include "wiring.hpp"

namespace firmware {

// uses-cert: stamp GOLD 23FD-9421-5531-1D88
boot::HealthSections healthSections(const Foundations& base,
                                    const HealthMembers& members,
                                    const boot::IHealthSection& power)
{
    const auto list = std::to_array<const boot::IHealthSection*>(
        {&base.bluetooth.section, &base.confirmation.section,
         &members.recovery, &members.record, &members.radio.section,
         &members.fs, &members.apSection, &members.bound.services, &power,
         &base.maintenance.start.safeCopy.section, &members.bound.button,
         &base.maintenance.stores.access, &members.bound.dsp,
         &members.radio.extra.section});
    static_assert(std::tuple_size_v<decltype(list)> <=
                  boot::kMaxHealthSections);
    return boot::HealthSections::create(list).value_or(
        boot::HealthSections{});
}

}  // namespace firmware
