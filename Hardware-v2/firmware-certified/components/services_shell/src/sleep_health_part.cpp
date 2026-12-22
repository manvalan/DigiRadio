// uses-cert: stamp-file GOLD 115B-8173-931F-3795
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

// uses-cert: stamp GOLD C62B-7F82-B34A-007A
SleepHealthPart::SleepHealthPart(const svc::ISleepControl& control) noexcept
    : control_(control)
{
}

// uses-cert: stamp GOLD 5D46-8F8E-7840-E872
boot::SectionName SleepHealthPart::name() const
{
    return boot::SectionName::fixed(kSleepPartName);
}

// uses-cert: stamp GOLD B271-78B9-CE9A-593E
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
