// uses-cert: stamp-file GOLD C8D7-F226-424C-7368
/// @file
/// The parts of the health group "radio_extra" and the group.

#include "radio_extra_member.hpp"

#include <array>

#include "radio_health/health_member_constants.hpp"
#include "radio_health/scan_member_constants.hpp"

namespace firmware {

// uses-cert: stamp GOLD FF4C-705E-58CA-2B47
RadioExtraMember::RadioExtraMember(const radio::IRadioHealthSource& radio)
    : store(radio),
      scan(boot::SectionName::fixed(radio_health::kScanSectionName)),
      group(boot::GroupHealthSection::make(
          boot::SectionName::fixed(radio_health::kRadioExtraGroupName),
          std::to_array<const boot::IHealthSection*>(
              {&store, &scan}))),
      section(boot::SectionName::fixed(radio_health::kRadioExtraGroupName))
{
    if (group.has_value()) {
        section.bind(*group);
    }
}

// uses-cert: stamp GOLD D6CD-7C17-A18B-A1DA
void RadioExtraMember::bindScan(const radio::IScanSource& source)
{
    scan.bind(scanSection.emplace(source));
}

}  // namespace firmware
