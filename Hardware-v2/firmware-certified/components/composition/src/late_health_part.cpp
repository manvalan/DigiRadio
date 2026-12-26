// uses-cert: stamp-file GOLD 7FED-3674-458C-0EAC
/// @file
/// The health part before and after its section exists.
#include "composition/late_health_part.hpp"

namespace composition {

// uses-cert: stamp GOLD 7672-9121-CDE3-63E5
LateHealthPart::LateHealthPart(boot::SectionName name) noexcept : name_(name)
{
}

// uses-cert: stamp GOLD 63E2-7DE9-AC5A-FD34
void LateHealthPart::bind(const boot::IHealthSection& section) noexcept
{
    section_.store(&section);
}

// uses-cert: stamp GOLD FD10-E396-E5F9-D014
boot::SectionName LateHealthPart::name() const
{
    return name_;
}

// uses-cert: stamp GOLD 80E5-B22C-9449-3C1B
std::optional<boot::SectionValue> LateHealthPart::renderValue() const
{
    const boot::IHealthSection* section = section_.load();
    if (section == nullptr) {
        return std::nullopt;
    }
    return section->renderValue();
}

}  // namespace composition
