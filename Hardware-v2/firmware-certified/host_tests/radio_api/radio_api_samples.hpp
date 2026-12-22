// uses-cert: stamp-file GOLD AD66-517F-C908-2AD0
/// @file
/// Sample service lists of the radio adapter tests.
#pragma once

#include <algorithm>
#include <string_view>

#include "radio/dab_service_list.hpp"
#include "radio_api_test_constants.hpp"

namespace radio_api_test {

/// A list with one service that can play.
// uses-cert: stamp GOLD F6E6-7B78-6B7E-77C4
inline radio::ServiceList sampleList()
{
    radio::DabService service{};
    service.serviceId = kServiceId;
    service.componentCount = 2;
    service.componentIds[0] = kComponentId;
    service.componentIds[1] = kSecondComponentId;
    std::ranges::copy(std::string_view(kLabel), service.label.begin());
    radio::ServiceList list;
    list.append(service);
    return list;
}

}  // namespace radio_api_test
