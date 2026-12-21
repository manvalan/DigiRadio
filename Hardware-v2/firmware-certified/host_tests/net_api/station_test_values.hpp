// uses-cert: stamp-file GOLD 5C2F-FCEC-BB05-21E1
/// @file
/// Stations of the station tests of net_api.
#pragma once

#include "../services/typed_values.hpp"
#include "api_station_test_constants.hpp"
#include "svc/station.hpp"

namespace api_test {

using svc_test::channelOf;

/// An FM station, with a preset key.
// uses-cert: stamp GOLD 53DF-B75B-432D-2046
inline svc::Station jazzStation()
{
    return *svc::Station::fm(core::Frequency<core::kHz>{kJazzKhz},
                             *svc::StationName::make("Jazz FM"),
                             *svc::PresetSlot::make(kJazzSlot));
}

/// A DAB station with its service.
// uses-cert: stamp GOLD B856-6DC5-0505-2173
inline svc::Station bbcStation()
{
    return *svc::Station::dab(
        {channelOf(kBbcIndex), kBbcService, kBbcComponent},
        *svc::StationName::make("BBC"));
}

}  // namespace api_test
