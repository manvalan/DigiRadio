// uses-cert: stamp-file GOLD 58BA-387C-5766-2664
/// @file
/// The last scan for the health card.

#include "radio_health/scan_health_section.hpp"

#include <cstdint>
#include <utility>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "radio_health/scan_member_constants.hpp"

namespace radio_health {

// uses-cert: stamp GOLD C34F-56A0-D3D0-7491
ScanHealthSection::ScanHealthSection(
    const radio::IScanSource& source) noexcept
    : source_(source)
{
}

// uses-cert: stamp GOLD A25D-DC4D-7B61-B55A
boot::SectionName ScanHealthSection::name() const
{
    return boot::SectionName::fixed(kScanSectionName);
}

// uses-cert: stamp GOLD CE39-E2F2-5BAC-DACE
std::optional<boot::SectionValue> ScanHealthSection::renderValue() const
{
    const radio::ScanReport report = source_.report();
    boot::JsonObjectBuilder json;
    json.addText(kScanStateField,
                 kScanStateNames[std::to_underlying(report.state)]);
    json.addText(kScanKindField,
                 kScanKindNames[std::to_underlying(report.kind)]);
    json.addNumber(kScanMsField,
                   static_cast<std::uint64_t>(report.duration.value()));
    const bool whole =
        report.completeness == radio::ScanCompleteness::Complete;
    json.addLiteral(kScanCompleteField,
                    whole ? boot::kJsonTrue : boot::kJsonFalse);
    return boot::sectionValueOrNone(json.str());
}

}  // namespace radio_health
