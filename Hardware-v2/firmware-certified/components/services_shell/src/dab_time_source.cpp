// uses-cert: stamp-file GOLD 5B7C-1B8B-3968-61D5
/// @file
/// From a DAB reading to a sample.

#include "svc_shell/dab_time_source.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD 3777-0AB8-A228-58D3
DabTimeSource::DabTimeSource(const radio::IDabTimeSource& radio)
    : radio_(radio)
{
}

// uses-cert: stamp GOLD 7D56-B743-C619-1D36
std::optional<svc::TimeSample> DabTimeSource::latest() const
{
    const std::optional<radio::DabTimeReading> reading = radio_.latestTime();
    if (!reading) {
        return std::nullopt;
    }
    return svc::TimeSample{svc::UtcTime{reading->sinceUnixEpoch},
                           reading->readAt, svc::TimeSource::Dab};
}

}  // namespace svc_shell
