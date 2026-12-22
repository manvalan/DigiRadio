// uses-cert: stamp-file GOLD DBAF-11F8-7948-BB02
/// @file
/// JSON of the health part of the profiles.

#include "svc_shell/profile_health_section.hpp"

#include <cstddef>

#include "boot/json_writer.hpp"
#include "svc_shell/profile_health_constants.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD A996-F8EF-F862-4DDD
ProfileHealthSection::ProfileHealthSection(
    const svc::ProfileBook& book,
    const svc::ProfileApplier& applier) noexcept
    : book_(book), applier_(applier)
{
}

// uses-cert: stamp GOLD 2857-CC92-3557-33CF
boot::SectionName ProfileHealthSection::name() const
{
    return boot::SectionName::fixed(kProfilesPartName);
}

// uses-cert: stamp GOLD 3564-687C-78E2-A495
std::optional<std::string> ProfileHealthSection::renderValue() const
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
    return json.str();
}

}  // namespace svc_shell
