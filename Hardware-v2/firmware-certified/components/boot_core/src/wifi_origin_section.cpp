// uses-cert: stamp-file GOLD 1E4F-0478-AAA0-2ED7
/// @file
/// JSON value of the "wifi_origin" health member.

#include "boot/wifi_origin_section.hpp"

#include "boot/json_writer.hpp"
#include "boot/wifi_origin_section_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 1697-E6D0-76D3-6FDB
WifiOriginSection::WifiOriginSection(const WifiStatusCell& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD F1F4-66AA-4D1A-E949
SectionName WifiOriginSection::name() const
{
    return SectionName::fixed(kWifiOriginSectionName);
}

// uses-cert: stamp GOLD 4BDF-3799-6B7D-3184
std::optional<SectionValue> WifiOriginSection::renderValue() const
{
    const bool safe = status_.read().origin == CredentialOrigin::Safe;
    return sectionValueOrNone(quoteJsonText(
        safe ? kWifiOriginSafe : kWifiOriginProduction));
}

}  // namespace boot
