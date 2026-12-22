// uses-cert: stamp-file GOLD 721C-9210-70E2-3176
/// @file
/// JSON of the health part of the profiles.

#include "svc_shell/profile_health_section.hpp"

#include <cstddef>

#include "boot/json_writer.hpp"
#include "svc_shell/profile_health_constants.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD 437A-A236-4604-4696
ProfileHealthSection::ProfileHealthSection(
    const svc::ProfileBook& book,
    const svc::ProfileApplier& applier) noexcept
    : book_(book), applier_(applier)
{
}

// uses-cert: stamp GOLD 7C44-3CCE-4953-CCB8
boot::SectionName ProfileHealthSection::name() const
{
    return boot::SectionName::fixed(kProfilesPartName);
}

// uses-cert: stamp GOLD 3257-3A5B-966A-4855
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
