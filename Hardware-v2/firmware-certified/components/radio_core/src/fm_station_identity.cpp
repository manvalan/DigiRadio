// uses-cert: stamp-file GOLD 6022-FC5F-AB85-AA19
/// @file
/// The FM station reader.

#include "radio/fm_station_identity.hpp"

namespace radio {

// uses-cert: stamp GOLD EC19-D499-72AE-02E1
std::optional<FmStation> FmStationReader::station() const
{
    return station_;
}

// uses-cert: stamp GOLD A769-7C14-E41B-9E6D
void FmStationReader::forget() noexcept
{
    station_.reset();
}

// uses-cert: stamp GOLD 3610-45A2-C3B7-B9D9
RadioStatus FmStationReader::read(RadioHardware& radio)
{
    const RadioStatus polled = radio.tuners.fm().pollRds();
    const RdsSnapshot heard = radio.tuners.fm().programme();
    if (heard.station.programId) {
        station_ = FmStation{*heard.station.programId, heard.alternates};
    }
    return polled;
}

}  // namespace radio
