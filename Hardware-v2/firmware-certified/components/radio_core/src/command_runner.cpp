// uses-cert: stamp-file GOLD A09B-C2F9-37C4-2F11
/// @file
/// The radio commands.

#include "radio/command_runner.hpp"

namespace radio {

// uses-cert: stamp GOLD 60C9-73A3-D2C1-CB15
CommandRunner::CommandRunner(const RadioParts& parts,
                             StoreState store) noexcept
    : tuners_(parts.transport, parts.loader, parts.stc),
      band_(parts.loader, tuners_, store)
{
}

// uses-cert: stamp GOLD D501-01BD-1462-3FA1
RadioStatus CommandRunner::run(const RadioCommand& command)
{
    return std::visit([this](const auto& each) { return apply(each); },
                      command);
}

// uses-cert: stamp GOLD CECA-1BF4-B168-D244
void CommandRunner::addReadings(RadioHealth& readings) const noexcept
{
    readings.chip = band_.chip();
    tuners_.addReadings(readings);
}

// uses-cert: stamp GOLD 129D-796A-AEAC-F6F9
RadioStatus CommandRunner::apply(const command::Boot& boot)
{
    return band_.ensure(boot.band);
}

// uses-cert: stamp GOLD 47A8-C1EC-7287-E415
RadioStatus CommandRunner::apply(const command::TuneFm& tune)
{
    return band_.ensure(Band::Fm).and_then(
        [&] { return tuners_.fm().tune(tune.frequency); });
}

// uses-cert: stamp GOLD 3622-420F-4D9B-534A
RadioStatus CommandRunner::apply(const command::TuneDab& tune)
{
    return band_.ensureDabPlan().and_then(
        [&] { return tuners_.dab().tune(tune.channel); });
}

// uses-cert: stamp GOLD CC95-4596-B0A5-88F7
RadioStatus CommandRunner::apply(const command::Shutdown&)
{
    return band_.shutdown();
}

}  // namespace radio
