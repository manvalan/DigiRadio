// uses-cert: stamp-file GOLD 8DCA-CC89-F103-BF46
/// @file
/// Where the station routes of this board reach: the parts of the audio
/// side. Apart from station_routes.cpp, which the host tests build.
#include "board_parts.hpp"

namespace firmware {

/// The playback memory is the listener's choice the resume reads back.
// uses-cert: stamp GOLD 9EDE-E65F-7534-0DA9
StationPorts stationPortsOf(AudioSide& audio,
                            const core::IMonotonicClock& clock) noexcept
{
    ServicesSide& services = audio.services;
    return StationPorts{services.library.stations, services.library.stations,
                        audio.ports.tuner, services.library.playback, clock};
}

}  // namespace firmware
