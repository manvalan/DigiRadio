// uses-cert: stamp-file GOLD 5CFB-72CA-7C9A-C90B
/// @file
/// The last scan for the health card.

#include "radio_health/scan_health_section.hpp"

#include <cstdint>
#include <utility>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "radio_health/scan_member_constants.hpp"

namespace radio_health {

// uses-cert: stamp GOLD 22AB-588C-A4B7-5666
ScanHealthSection::ScanHealthSection(
    const radio::IScanSource& source) noexcept
    : source_(source)
{
}

// uses-cert: stamp GOLD 7D11-4320-3BF1-33D9
std::string_view ScanHealthSection::name() const
{
    return kScanSectionName;
}

// uses-cert: stamp GOLD F748-82A5-A0EA-9CF6
std::optional<std::string> ScanHealthSection::renderValue() const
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
    return json.str();
}

}  // namespace radio_health
