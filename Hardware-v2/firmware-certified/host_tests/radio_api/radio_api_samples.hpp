// uses-cert: stamp-file GOLD F89E-0861-D61C-FD44
/// @file
/// Sample service lists of the radio adapter tests.
#pragma once

#include <algorithm>
#include <string_view>

#include "radio/dab_service_list.hpp"
#include "radio_api_test_constants.hpp"

namespace radio_api_test {

/// A list with one service that can play.
// uses-cert: stamp GOLD 9768-1CEC-A988-5F40
inline radio::ServiceList sampleList()
{
    radio::DabService service{};
    service.serviceId = radio::DabServiceId{kServiceId};
    service.componentCount = 2;
    service.componentIds[0] = radio::DabComponentId{kComponentId};
    service.componentIds[1] =
        radio::DabComponentId{kSecondComponentId};
    std::ranges::copy(std::string_view(kLabel), service.label.begin());
    radio::ServiceList list;
    list.append(service);
    return list;
}

}  // namespace radio_api_test
