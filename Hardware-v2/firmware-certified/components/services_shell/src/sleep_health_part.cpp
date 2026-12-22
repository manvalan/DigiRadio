// uses-cert: stamp-file GOLD 3B22-9110-EC96-B419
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

// uses-cert: stamp GOLD DC99-A753-6917-2481
SleepHealthPart::SleepHealthPart(const svc::ISleepControl& control) noexcept
    : control_(control)
{
}

// uses-cert: stamp GOLD BF7D-80FF-FAC4-9EEA
boot::SectionName SleepHealthPart::name() const
{
    return boot::SectionName::fixed(kSleepPartName);
}

// uses-cert: stamp GOLD C9A2-6BA9-E291-EC7F
std::optional<std::string> SleepHealthPart::renderValue() const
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
    return json.str();
}

}  // namespace svc_shell
