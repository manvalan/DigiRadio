// uses-cert: stamp-file GOLD 7476-9734-267B-EDBA
/// @file
/// JSON value of the "recovery" health section.

#include "boot/recovery_section.hpp"

#include "boot/json_writer.hpp"
#include "boot/recovery_section_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD C8C5-DA46-131D-BC24
RecoverySection::RecoverySection(const SafeReturnStatusCell& safeReturn)
    : safeReturn_(safeReturn)
{
}

// uses-cert: stamp GOLD FF36-E752-33F3-B1C8
std::string_view RecoverySection::name() const
{
    return kRecoverySectionName;
}

// uses-cert: stamp GOLD A6EC-D5F7-5EB1-994C
std::optional<std::string> RecoverySection::renderValue() const
{
    const bool failed = safeReturn_.get() == SafeReturnStatus::Failed;
    JsonObjectBuilder json;
    json.addText(kRecoverySafeReturnField,
                 failed ? kRecoverySafeReturnFailed : kRecoverySafeReturnOk);
    return json.str();
}

}  // namespace boot
