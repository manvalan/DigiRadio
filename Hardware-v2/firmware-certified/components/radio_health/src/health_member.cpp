// uses-cert: stamp-file GOLD 1711-7A2E-D4E7-5E08
/// @file
/// Fields of the "radio" object, in the order the card shows them.

#include "radio_health/health_member.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "radio_health/health_member_constants.hpp"

namespace radio_health {

// uses-cert: stamp GOLD FCD3-27FA-CABC-3971
std::string renderRadioMember(const radio::RadioHealth& health)
{
    boot::JsonObjectBuilder json;
    json.addLiteral(kAnalogField,
                    health.analog ? boot::kJsonTrue : boot::kJsonFalse);
    return json.str();
}

}  // namespace radio_health
