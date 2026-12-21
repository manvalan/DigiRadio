// uses-cert: stamp-file GOLD 5464-2B9C-76F0-29AF
/// @file
/// The radio commands.

#include "radio/command_runner.hpp"

namespace radio {

// uses-cert: stamp GOLD B32A-C8AE-3310-A7AC
CommandRunner::CommandRunner(const RadioParts& parts,
                             StoreState store) noexcept
    : tuners_(parts.transport, parts.loader, parts.stc),
      band_(parts.loader, tuners_, store)
{
}

// uses-cert: stamp GOLD 3480-150C-00A7-2216
RadioStatus CommandRunner::run(const RadioCommand& command)
{
    return std::visit([this](const auto& each) { return apply(each); },
                      command);
}

// uses-cert: stamp GOLD 2F3F-04CC-4293-F8A8
std::optional<ServiceList> CommandRunner::services() const noexcept
{
    return tuners_.services();
}

// uses-cert: stamp GOLD 01E6-0355-223A-3ABB
void CommandRunner::addReadings(RadioHealth& readings) const noexcept
{
    readings.chip = band_.chip();
    tuners_.addReadings(readings);
}

// uses-cert: stamp GOLD A6A3-1461-42E0-D6E6
RadioStatus CommandRunner::apply(const command::Boot& boot)
{
    return band_.ensure(boot.band);
}

// uses-cert: stamp GOLD E5B7-1851-ECAD-37F2
RadioStatus CommandRunner::apply(const command::TuneFm& tune)
{
    return band_.ensure(Band::Fm).and_then(
        [&] { return tuners_.fm().tune(tune.frequency); });
}

// uses-cert: stamp GOLD C203-296D-1D3F-4621
RadioStatus CommandRunner::apply(const command::TuneDab& tune)
{
    return band_.ensureDabPlan().and_then(
        [&] { return tuners_.tuneDab(tune.channel); });
}

// uses-cert: stamp GOLD 68C1-D5D6-445D-0A68
RadioStatus CommandRunner::apply(const command::LoadServices&)
{
    return tuners_.dab().loadServiceList();
}

// uses-cert: stamp GOLD 61E9-A40A-ACEC-C9A6
RadioStatus CommandRunner::apply(const command::StartService& start)
{
    return tuners_.startService(start.service);
}

// uses-cert: stamp GOLD 9D00-F4EB-39BD-3AAB
RadioStatus CommandRunner::apply(const command::StopService&)
{
    return tuners_.stopService();
}

// uses-cert: stamp GOLD C3B7-3E13-87E2-C2FC
RadioStatus CommandRunner::apply(const command::Shutdown&)
{
    return band_.shutdown();
}

}  // namespace radio
