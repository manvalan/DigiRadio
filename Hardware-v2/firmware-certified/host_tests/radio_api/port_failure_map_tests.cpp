// uses-cert: stamp-file GOLD F439-87E8-3DD3-29A1
/// @file
/// Host tests of the failures the tuner port answers.

#include <array>
#include <utility>

#include <gtest/gtest.h>

#include "radio_api/port_failure_map.hpp"

namespace {

using api::PortFailure;
using radio::RadioError;
using radio_api::portFailureOf;

/// Every error of the radio with the failure it must give.
constexpr auto kExpected =
    std::to_array<std::pair<RadioError, PortFailure>>({
        {RadioError::Timeout, PortFailure::Timeout},
        {RadioError::ChipMute, PortFailure::Unavailable},
        {RadioError::CommandRejected, PortFailure::Rejected},
        {RadioError::BadReply, PortFailure::Unavailable},
        {RadioError::BadArgument, PortFailure::Rejected},
        {RadioError::NotReady, PortFailure::Unavailable},
        {RadioError::ImageMissing, PortFailure::Unavailable},
        {RadioError::ImageCorrupt, PortFailure::Unavailable},
        {RadioError::NotBooted, PortFailure::NotBooted},
        {RadioError::WrongBand, PortFailure::Unavailable},
        {RadioError::Bus, PortFailure::Unavailable},
        {RadioError::Gpio, PortFailure::Unavailable},
        {RadioError::AnalogOff, PortFailure::AnalogOff},
        {RadioError::UnknownService, PortFailure::NotFound},
        {RadioError::Busy, PortFailure::Busy},
    });

static_assert(kExpected.size() ==
              std::to_underlying(radio::kLastRadioError) + 1);

// uses-cert: stamp GOLD 9EC8-8A01-6410-FC41
TEST(PortFailureMap, mapsEveryRadioError)
{
    for (const auto& [error, failure] : kExpected) {
        EXPECT_EQ(portFailureOf(error), failure)
            << static_cast<int>(error);
    }
}

// uses-cert: stamp GOLD 41B1-0235-55EA-8A8D
TEST(PortFailureMap, mapsTheFailuresOfTheQueue)
{
    EXPECT_EQ(portFailureOf(radio_api::QueueFailure::Timeout),
              PortFailure::Timeout);
    EXPECT_EQ(portFailureOf(radio_api::QueueFailure::Full),
              PortFailure::Unavailable);
}

}  // namespace
