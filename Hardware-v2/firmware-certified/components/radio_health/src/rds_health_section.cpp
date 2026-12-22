// uses-cert: stamp-file GOLD 2FF9-3A49-3B2E-BA5A
/// @file
/// The "rds" section.

#include "radio_health/rds_health_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "radio_health/rds_health_constants.hpp"

namespace radio_health {

// uses-cert: stamp GOLD 38ED-09C6-60B6-AAC3
RdsHealthSection::RdsHealthSection(const radio::IRdsSource& rds) noexcept
    : rds_(rds)
{
}

// uses-cert: stamp GOLD 58BB-764B-B584-2E6A
std::string_view RdsHealthSection::name() const
{
    return kRdsSectionName;
}

// uses-cert: stamp GOLD D018-3E4D-7ADB-ED8C
std::optional<std::string> RdsHealthSection::renderValue() const
{
    const radio::RdsStats counted = rds_.reception();
    const bool locked = rds_.snapshot().sync == radio::RdsSync::Locked;
    boot::JsonObjectBuilder json;
    json.addLiteral(kRdsSyncField,
                    locked ? boot::kJsonTrue : boot::kJsonFalse);
    json.addNumber(kRdsGroupsField, counted.read);
    json.addNumber(kRdsRejectedField, counted.rejected);
    json.addNumber(kRdsLostField, counted.losses);
    return json.str();
}

}  // namespace radio_health
