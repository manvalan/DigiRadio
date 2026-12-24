// uses-cert: stamp-file GOLD D4AE-3F88-3893-06D6
/// @file
/// Where the station routes of this board reach: the parts of the audio
/// side. Apart from station_routes.cpp, which the host tests build.
#include "board_parts.hpp"

namespace firmware {

/// The playback memory is the listener's choice the resume reads back.
// uses-cert: stamp GOLD 1181-FEA8-65B6-D702
StationPorts stationPortsOf(AudioSide& audio,
                            const core::IMonotonicClock& clock) noexcept
{
    ServicesSide& services = audio.services;
    return StationPorts{services.library.stations, services.library.stations,
                        audio.ports.listener.tuner, services.library.playback,
                        clock};
}

}  // namespace firmware
