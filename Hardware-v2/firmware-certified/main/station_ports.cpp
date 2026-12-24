// uses-cert: stamp-file GOLD 5867-4B74-99AB-1D5C
/// @file
/// Where the station routes of this board reach: the parts of the audio
/// side. Apart from station_routes.cpp, which the host tests build.
#include "board_parts.hpp"

namespace firmware {

/// The playback memory is the listener's choice the resume reads back.
// uses-cert: stamp GOLD 1B77-6E6C-22CD-01E1
StationPorts stationPortsOf(AudioSide& audio,
                            const core::IMonotonicClock& clock) noexcept
{
    ServicesSide& services = audio.services;
    return StationPorts{services.library.stations, services.library.stations,
                        audio.ports.listener.tuner, services.library.playback,
                        clock};
}

}  // namespace firmware
