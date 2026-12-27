// uses-cert: stamp-file GOLD 364E-0A88-CC5B-E872
/// @file
/// The last scan for the health card.

#include "radio_health/scan_health_section.hpp"

#include <cstdint>
#include <string>
#include <utility>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "radio/radio_error_name.hpp"
#include "radio_health/scan_member_constants.hpp"

namespace radio_health {

namespace {

/// The object of a refused command.
// uses-cert: stamp GOLD B753-6755-1632-274A
std::string faultText(const radio::ScanFault& fault)
{
    boot::JsonObjectBuilder json;
    json.addNumber(kScanFaultKhzField,
                   static_cast<std::uint64_t>(fault.frequency.value()));
    json.addNumber(kScanFaultCommandField, fault.command);
    json.addText(kScanFaultErrorField, radio::radioErrorName(fault.error));
    return json.str();
}

}  // namespace

// uses-cert: stamp GOLD F57C-5118-BED4-0C47
ScanHealthSection::ScanHealthSection(
    const radio::IScanSource& source) noexcept
    : source_(source)
{
}

// uses-cert: stamp GOLD 0BF5-1A17-916A-87BF
boot::SectionName ScanHealthSection::name() const
{
    return boot::SectionName::fixed(kScanSectionName);
}

// uses-cert: stamp GOLD 1291-81BC-C55A-FA1D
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
    if (report.tally.fault) {
        json.addLiteral(kScanFaultField, faultText(*report.tally.fault));
    }
    return boot::sectionValueOrNone(json.str());
}

}  // namespace radio_health
