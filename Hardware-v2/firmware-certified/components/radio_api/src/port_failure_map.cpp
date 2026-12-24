// uses-cert: stamp-file GOLD 16A2-B79E-BEBB-4861
/// @file
/// The failures of the radio and of its queue.

#include "radio_api/port_failure_map.hpp"

#include <utility>

#include "radio_api/port_failure_constants.hpp"

namespace radio_api {

// uses-cert: stamp GOLD F744-FC9F-8D8E-CABD
api::PortFailure portFailureOf(radio::RadioError error) noexcept
{
    return kPortFailures[std::to_underlying(error)];
}

// uses-cert: stamp GOLD 08F2-C005-85C8-124C
api::PortFailure portFailureOf(QueueFailure failure) noexcept
{
    return failure == QueueFailure::Timeout ? api::PortFailure::Timeout
                                            : api::PortFailure::Unavailable;
}

}  // namespace radio_api
