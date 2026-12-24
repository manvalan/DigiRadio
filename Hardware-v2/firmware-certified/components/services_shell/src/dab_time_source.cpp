// uses-cert: stamp-file GOLD FA37-CC13-45B0-0093
/// @file
/// From a DAB reading to a sample.

#include "svc_shell/dab_time_source.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD 252E-43CC-A2D1-B240
DabTimeSource::DabTimeSource(const radio::IDabTimeSource& radio)
    : radio_(radio)
{
}

// uses-cert: stamp GOLD 5A1D-D2EC-9EBD-78DB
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
