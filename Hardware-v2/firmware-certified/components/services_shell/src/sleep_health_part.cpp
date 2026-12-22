// uses-cert: stamp-file GOLD C9AA-CB02-C9E2-F3BD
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

// uses-cert: stamp GOLD 4A59-31EE-BDA4-7BD7
SleepHealthPart::SleepHealthPart(const svc::ISleepControl& control) noexcept
    : control_(control)
{
}

// uses-cert: stamp GOLD 167B-3A6C-BE20-1A8E
std::string_view SleepHealthPart::name() const { return kSleepPartName; }

// uses-cert: stamp GOLD 271B-0FC6-20EF-2368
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
