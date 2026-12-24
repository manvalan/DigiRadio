// uses-cert: stamp-file GOLD A079-D154-257F-7898
/// @file
/// Where the station routes of this board reach: the parts of the audio
/// side. Apart from station_routes.cpp, which the host tests build.
#include "board_parts.hpp"

namespace firmware {

/// The playback memory is the listener's choice the resume reads back.
// uses-cert: stamp GOLD 8172-3CA9-AB02-EDD1
StationPorts stationPortsOf(AudioSide& audio,
                            const core::IMonotonicClock& clock) noexcept
{
    ServicesSide& services = audio.services;
    return StationPorts{services.library.stations, services.library.stations,
                        audio.ports.tuner, services.library.playback, clock};
}

}  // namespace firmware
