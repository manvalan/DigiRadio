// uses-cert: stamp-file GOLD CD56-BB92-74EC-0F4F
/// @file
/// The radio commands.

#include "radio/command_runner.hpp"

namespace radio {

// uses-cert: stamp GOLD 494C-0991-ADAE-B206
CommandRunner::CommandRunner(const RadioParts& parts,
                             HealthBox& box) noexcept
    : tuners_(parts.transport, parts.loader, parts.stc),
      band_(parts.loader, tuners_, box)
{
}

// uses-cert: stamp GOLD D59A-CA01-5C65-A447
RadioStatus CommandRunner::run(const RadioCommand& command)
{
    return std::visit([this](const auto& each) { return apply(each); },
                      command);
}

// uses-cert: stamp GOLD A53C-44C7-9B59-43CD
std::optional<ServiceList> CommandRunner::services() const noexcept
{
    return tuners_.services();
}

// uses-cert: stamp GOLD 5C5C-77BA-2943-C0C9
void CommandRunner::addReadings(RadioHealth& readings) const noexcept
{
    readings.chip = band_.chip();
    tuners_.addReadings(readings);
}

// uses-cert: stamp GOLD 96C9-4351-E899-3A74
RadioStatus CommandRunner::apply(const command::Boot& boot)
{
    return band_.ensure(boot.band);
}

// uses-cert: stamp GOLD 6CCF-8C57-B373-928F
RadioStatus CommandRunner::apply(const command::TuneFm& tune)
{
    return band_.ensure(Band::Fm).and_then(
        [&] { return tuners_.fm().tune(tune.frequency); });
}

// uses-cert: stamp GOLD FD73-4688-DEF1-BEF7
RadioStatus CommandRunner::apply(const command::TuneDab& tune)
{
    return band_.ensureDabPlan().and_then(
        [&] { return tuners_.tuneDab(tune.channel); });
}

// uses-cert: stamp GOLD 2679-E0CD-1CBF-7DDB
RadioStatus CommandRunner::apply(const command::LoadServices&)
{
    return tuners_.dab().loadServiceList();
}

// uses-cert: stamp GOLD 95D9-18F9-7277-D181
RadioStatus CommandRunner::apply(const command::StartService& start)
{
    return tuners_.startService(start.service);
}

// uses-cert: stamp GOLD 4E2C-2542-3E22-FD0A
RadioStatus CommandRunner::apply(const command::StopService&)
{
    return tuners_.stopService();
}

// uses-cert: stamp GOLD 3B4C-8364-BDF5-598F
RadioStatus CommandRunner::apply(const command::Refresh&)
{
    const RadioBoot chip = band_.chip();
    if (!chip.booted) {
        return {};
    }
    if (chip.band == RadioBand::Fm) {
        return tuners_.fm().refresh();
    }
    return tuners_.dab().refresh().and_then(
        [&] { return tuners_.dab().refreshServiceList(); });
}

// uses-cert: stamp GOLD 4BB9-9860-5514-19B0
RadioStatus CommandRunner::apply(const command::Shutdown&)
{
    return band_.shutdown();
}

}  // namespace radio
