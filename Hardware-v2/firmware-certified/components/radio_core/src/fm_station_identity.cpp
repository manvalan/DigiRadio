// uses-cert: stamp-file GOLD 00A6-3191-B04E-6871
/// @file
/// The FM station reader.

#include "radio/fm_station_identity.hpp"

namespace radio {

// uses-cert: stamp GOLD 2ED1-3BA5-C28E-4C40
std::optional<FmStation> FmStationReader::station() const
{
    return station_;
}

// uses-cert: stamp GOLD 226F-845D-4B3F-A571
void FmStationReader::forget() noexcept
{
    station_.reset();
}

// uses-cert: stamp GOLD AB50-F4BC-F868-34AF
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
