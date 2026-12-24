// uses-cert: stamp-file GOLD 4627-2B0D-DF3F-1A28
/// @file
/// JSON of the health part of the profiles.

#include "svc_shell/profile_health_section.hpp"

#include <cstddef>

#include "boot/json_writer.hpp"
#include "svc_shell/profile_health_constants.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD BD89-8431-DEB7-C0C6
ProfileHealthSection::ProfileHealthSection(
    const svc::ProfileBook& book,
    const svc::ProfileApplier& applier) noexcept
    : book_(book), applier_(applier)
{
}

// uses-cert: stamp GOLD 4CDC-89E1-DAD5-662D
boot::SectionName ProfileHealthSection::name() const
{
    return boot::SectionName::fixed(kProfilesPartName);
}

// uses-cert: stamp GOLD 85B3-986B-04D3-83AE
std::optional<boot::SectionValue> ProfileHealthSection::renderValue() const
{
    const svc::ProfileStatus status = book_.status();
    boot::JsonObjectBuilder json;
    json.addText(kProfileLoadField,
                 kProfileLoadWords[static_cast<std::size_t>(status.load)]);
    json.addText(kProfileWriteField,
                 kProfileWriteWords[static_cast<std::size_t>(status.write)]);
    json.addText(
        kProfileApplyField,
        kProfileApplyWords[static_cast<std::size_t>(applier_.lastApply())]);
    return boot::sectionValueOrNone(json.str());
}

}  // namespace svc_shell
