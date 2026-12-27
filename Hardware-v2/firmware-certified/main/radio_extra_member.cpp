// uses-cert: stamp-file GOLD 96C1-9104-E51A-085C
/// @file
/// The parts of the health group "radio_extra" and the group.

#include "radio_extra_member.hpp"

#include <array>

#include "radio_health/health_member_constants.hpp"
#include "radio_health/slide_health_constants.hpp"

namespace firmware {

// uses-cert: stamp GOLD E101-4643-F406-BCAE
RadioExtraMember::RadioExtraMember(const radio::IRadioHealthSource& radio)
    : store(radio),
      xtal(radio),
      slides(boot::SectionName::fixed(radio_health::kSlidesPartName)),
      group(boot::GroupHealthSection::make(
          boot::SectionName::fixed(radio_health::kRadioExtraGroupName),
          std::to_array<const boot::IHealthSection*>(
              {&store, &xtal, &slides}))),
      section(boot::SectionName::fixed(radio_health::kRadioExtraGroupName))
{
    if (group.has_value()) {
        section.bind(*group);
    }
}

// uses-cert: stamp GOLD 2BE6-057B-6629-9A4D
void RadioExtraMember::bindSlides(const radio::ISlideHealthSource& source)
{
    slides.bind(slideSection.emplace(source));
}

}  // namespace firmware
