// uses-cert: stamp-file GOLD F78B-4AC0-B0EF-4BAF
/// @file
/// Stations of the station tests of net_api.
#pragma once

#include "api_station_test_constants.hpp"
#include "svc/station.hpp"

namespace api_test {

/// An FM station, with a preset key.
// uses-cert: stamp GOLD 750D-4DDC-D48E-2F78
inline svc::Station jazzStation()
{
    return *svc::Station::fm(kJazzKhz, *svc::StationName::create("Jazz FM"),
                             *svc::PresetSlot::create(kJazzSlot));
}

/// A DAB station with its service.
// uses-cert: stamp GOLD A3AB-C43D-E246-F872
inline svc::Station bbcStation()
{
    return *svc::Station::dab({kBbcIndex, kBbcService, kBbcComponent},
                              *svc::StationName::create("BBC"));
}

}  // namespace api_test
