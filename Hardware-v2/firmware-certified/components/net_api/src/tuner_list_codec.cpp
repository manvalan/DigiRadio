// uses-cert: stamp-file GOLD F079-714C-A812-8D2E
/// @file
/// The JSON of the service list and of the seek answer.

#include "api/tuner_codec.hpp"

#include <string_view>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"

namespace api {

namespace {

/// One programme of the list.
// uses-cert: stamp GOLD E1EE-8D52-D6FF-98F2
JsonBuilder serviceObject(const DabServiceView &service)
{
    const std::string_view label(service.label);
    JsonBuilder object;
    object.addUnsigned(keys::kServiceId, service.serviceId);
    object.addUnsigned(keys::kComponentId, service.componentId);
    object.addText(keys::kLabel, label.substr(0, label.find('\0')));
    return object;
}

}  // namespace

// uses-cert: stamp GOLD A0B9-2C6A-429F-E407
std::string serializeServices(std::span<const DabServiceView> services)
{
    JsonArrayBuilder list;
    for (const DabServiceView &service : services) {
        list.addObject(serviceObject(service));
    }
    JsonBuilder body;
    body.addArray(keys::kServices, list);
    return body.str();
}

// uses-cert: stamp GOLD D22A-B540-7813-06F2
std::string serializeSeekResult(std::uint32_t frequencyKhz)
{
    JsonBuilder body;
    body.addUnsigned(keys::kFrequencyKhz, frequencyKhz);
    return body.str();
}

}  // namespace api
