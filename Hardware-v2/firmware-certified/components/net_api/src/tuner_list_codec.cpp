// uses-cert: stamp-file GOLD 8FEC-1D93-0326-1172
/// @file
/// The JSON of the service list and of the seek answer.

#include "api/tuner_codec.hpp"

#include <string_view>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"

namespace api {

namespace {

/// One programme of the list.
// uses-cert: stamp GOLD 1FAB-4E54-C8E5-BB62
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

// uses-cert: stamp GOLD 2C42-0FD0-4A42-EC6B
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

// uses-cert: stamp GOLD 353F-54B3-2D52-1E33
std::string serializeSeekResult(core::Frequency<core::kHz> reached)
{
    JsonBuilder body;
    body.addSigned(keys::kFrequencyKhz, reached.value());
    return body.str();
}

}  // namespace api
