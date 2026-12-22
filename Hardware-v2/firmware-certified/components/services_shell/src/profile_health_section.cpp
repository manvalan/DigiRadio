// uses-cert: stamp-file GOLD E6BD-9DE2-0056-0333
/// @file
/// JSON of the health part of the profiles.

#include "svc_shell/profile_health_section.hpp"

#include <cstddef>

#include "boot/json_writer.hpp"
#include "svc_shell/profile_health_constants.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD B21A-7CDF-C7C8-403E
ProfileHealthSection::ProfileHealthSection(
    const svc::ProfileBook& book,
    const svc::ProfileApplier& applier) noexcept
    : book_(book), applier_(applier)
{
}

// uses-cert: stamp GOLD 84C3-B464-2A6B-5A23
std::string_view ProfileHealthSection::name() const
{
    return kProfilesPartName;
}

// uses-cert: stamp GOLD 3C69-4E1F-5141-D69E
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
