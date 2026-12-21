// uses-cert: stamp-file GOLD A258-9147-E581-2655
/// @file
/// The radio commands.

#include "radio/command_runner.hpp"

namespace radio {

// uses-cert: stamp GOLD 7EC4-19BD-8EB6-02FD
CommandRunner::CommandRunner(const RadioParts& parts,
                             const StoreReport& store) noexcept
    : tuners_(parts.transport, parts.loader, parts.stc),
      band_(parts.loader, tuners_, store)
{
}

// uses-cert: stamp GOLD BCA0-4F9A-4710-FD11
RadioStatus CommandRunner::run(const RadioCommand& command)
{
    return std::visit([this](const auto& each) { return apply(each); },
                      command);
}

// uses-cert: stamp GOLD 6BF9-9476-2555-E4B2
std::optional<ServiceList> CommandRunner::services() const noexcept
{
    return tuners_.services();
}

// uses-cert: stamp GOLD 501C-46F8-945E-F579
void CommandRunner::addReadings(RadioHealth& readings) const noexcept
{
    readings.chip = band_.chip();
    tuners_.addReadings(readings);
}

// uses-cert: stamp GOLD F091-24FA-5789-7F60
RadioStatus CommandRunner::apply(const command::Boot& boot)
{
    return band_.ensure(boot.band);
}

// uses-cert: stamp GOLD 030D-746F-2F04-FA1E
RadioStatus CommandRunner::apply(const command::TuneFm& tune)
{
    return band_.ensure(Band::Fm).and_then(
        [&] { return tuners_.fm().tune(tune.frequency); });
}

// uses-cert: stamp GOLD 9DC7-CD03-407A-1C54
RadioStatus CommandRunner::apply(const command::TuneDab& tune)
{
    return band_.ensureDabPlan().and_then(
        [&] { return tuners_.tuneDab(tune.channel); });
}

// uses-cert: stamp GOLD 2797-2FC9-F3A7-596F
RadioStatus CommandRunner::apply(const command::LoadServices&)
{
    return tuners_.dab().loadServiceList();
}

// uses-cert: stamp GOLD 2062-6FC0-CF6F-8A07
RadioStatus CommandRunner::apply(const command::StartService& start)
{
    return tuners_.startService(start.service);
}

// uses-cert: stamp GOLD 96CE-79D0-0674-6952
RadioStatus CommandRunner::apply(const command::StopService&)
{
    return tuners_.stopService();
}

// uses-cert: stamp GOLD 4F5A-00A4-B72F-EFD6
RadioStatus CommandRunner::apply(const command::Refresh&)
{
    const RadioBoot chip = band_.chip();
    if (!chip.booted) {
        return {};
    }
    return chip.band == RadioBand::Fm ? tuners_.fm().refresh()
                                      : tuners_.dab().refresh();
}

// uses-cert: stamp GOLD A410-3ACB-EBDB-C67A
RadioStatus CommandRunner::apply(const command::Shutdown&)
{
    return band_.shutdown();
}

}  // namespace radio
