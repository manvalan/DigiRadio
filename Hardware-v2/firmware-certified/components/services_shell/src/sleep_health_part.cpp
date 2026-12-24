// uses-cert: stamp-file GOLD B32C-8AD9-A026-76A6
/// @file
/// JSON of the sleep.

#include "svc_shell/sleep_health_part.hpp"

#include <algorithm>
#include <cstdint>
#include <utility>

#include "boot/json_writer.hpp"
#include "svc/sleep_constants.hpp"
#include "svc_shell/services_shell_constants.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD 723A-4390-BD15-F7C4
SleepHealthPart::SleepHealthPart(const svc::ISleepControl& control) noexcept
    : control_(control)
{
}

// uses-cert: stamp GOLD A037-4BFB-73B7-0769
boot::SectionName SleepHealthPart::name() const
{
    return boot::SectionName::fixed(kSleepPartName);
}

// uses-cert: stamp GOLD 7603-89C7-CCF5-4658
std::optional<boot::SectionValue> SleepHealthPart::renderValue() const
{
    const svc::SleepStatus status = control_.status();
    boot::JsonObjectBuilder json;
    json.addText(kSleepPhaseField,
                 svc::kSleepPhaseTokens[std::to_underlying(status.phase)]);
    json.addNumber(kSleepLeftField, static_cast<std::uint32_t>(
                                        status.remaining.value()));
    json.addNumber(kSleepFailuresField,
                   static_cast<std::uint32_t>(
                       std::min(status.failures, kSleepFailuresShown)));
    return boot::sectionValueOrNone(json.str());
}

}  // namespace svc_shell
