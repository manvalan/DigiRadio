// uses-cert: stamp-file GOLD 176E-70FB-E62C-D66E
/// @file
/// Stations of the station tests of net_api.
#pragma once

#include "../services/typed_values.hpp"
#include "api_station_test_constants.hpp"
#include "svc/station.hpp"

namespace api_test {

using svc_test::channelOf;

/// An FM station, with a preset key.
// uses-cert: stamp GOLD E006-14AD-0D50-AF03
inline svc::Station jazzStation()
{
    return *svc::Station::fm(core::Frequency<core::kHz>{kJazzKhz},
                             *svc::StationName::make("Jazz FM"),
                             *svc::PresetSlot::make(kJazzSlot));
}

/// A DAB station with its service.
// uses-cert: stamp GOLD 6AA2-C6AD-99A2-1537
inline svc::Station bbcStation()
{
    return *svc::Station::dab(
        {channelOf(kBbcIndex), kBbcService, kBbcComponent},
        *svc::StationName::make("BBC"));
}

}  // namespace api_test
