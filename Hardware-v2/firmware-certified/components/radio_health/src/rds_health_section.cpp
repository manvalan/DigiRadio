// uses-cert: stamp-file GOLD 8E19-7CBC-4D34-BA0D
/// @file
/// The "rds" section.

#include "radio_health/rds_health_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "radio_health/rds_health_constants.hpp"

namespace radio_health {

// uses-cert: stamp GOLD 0BEF-7907-9EFE-9DFC
RdsHealthSection::RdsHealthSection(const radio::IRdsSource& rds) noexcept
    : rds_(rds)
{
}

// uses-cert: stamp GOLD 49A2-9EE7-88CA-1D6D
boot::SectionName RdsHealthSection::name() const
{
    return boot::SectionName::fixed(kRdsSectionName);
}

// uses-cert: stamp GOLD E9E1-E441-2635-D8B7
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
