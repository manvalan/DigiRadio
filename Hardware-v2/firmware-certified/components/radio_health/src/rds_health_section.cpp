// uses-cert: stamp-file GOLD 8E7E-EBD4-862D-7E93
/// @file
/// The "rds" section.

#include "radio_health/rds_health_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "radio_health/rds_health_constants.hpp"

namespace radio_health {

// uses-cert: stamp GOLD EBB6-7807-2A9A-CB8E
RdsHealthSection::RdsHealthSection(const radio::IRdsSource& rds) noexcept
    : rds_(rds)
{
}

// uses-cert: stamp GOLD 3D5B-0388-2756-DD67
boot::SectionName RdsHealthSection::name() const
{
    return boot::SectionName::fixed(kRdsSectionName);
}

// uses-cert: stamp GOLD 3FFB-7BAF-6EF9-C9D6
std::optional<boot::SectionValue> RdsHealthSection::renderValue() const
{
    const radio::RdsStats counted = rds_.reception();
    const bool locked = rds_.snapshot().sync == radio::RdsSync::Locked;
    boot::JsonObjectBuilder json;
    json.addLiteral(kRdsSyncField,
                    locked ? boot::kJsonTrue : boot::kJsonFalse);
    json.addNumber(kRdsGroupsField, counted.read);
    json.addNumber(kRdsRejectedField, counted.rejected);
    json.addNumber(kRdsLostField, counted.losses);
    return boot::sectionValueOrNone(json.str());
}

}  // namespace radio_health
