// uses-cert: stamp-file GOLD 7502-1082-C492-3DC3
/// @file
/// The members the components add to the health card, in one list.
#pragma once

#include "boot/health_section.hpp"
#include "boot/health_sections.hpp"

namespace firmware {

struct Foundations;
struct HealthMembers;

/// Members the components add to the health card. The list cannot be
/// refused: each section has its own name, not one of the card's.
[[nodiscard]] boot::HealthSections healthSections(
    const Foundations& base, const HealthMembers& members,
    const boot::IHealthSection& power);

}  // namespace firmware
