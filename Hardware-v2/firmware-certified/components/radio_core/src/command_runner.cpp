// uses-cert: stamp-file GOLD FBA9-D243-18CA-8482
/// @file
/// The radio commands.

#include "radio/command_runner.hpp"

namespace radio {

// uses-cert: stamp GOLD 04A9-AE33-57E3-3312
CommandRunner::CommandRunner(const RadioParts& parts,
                             StoreState store) noexcept
    : tuners_(parts.transport, parts.loader, parts.stc),
      band_(parts.loader, tuners_, store)
{
}

// uses-cert: stamp GOLD EF1A-44B3-AE0F-28FC
RadioStatus CommandRunner::run(const RadioCommand& command)
{
    return std::visit([this](const auto& each) { return apply(each); },
                      command);
}

// uses-cert: stamp GOLD 5B0C-440B-BABE-82BF
std::optional<ServiceList> CommandRunner::services() const noexcept
{
    return tuners_.services();
}

// uses-cert: stamp GOLD 2A37-AE48-00D8-A594
void CommandRunner::addReadings(RadioHealth& readings) const noexcept
{
    readings.chip = band_.chip();
    tuners_.addReadings(readings);
}

// uses-cert: stamp GOLD 3460-A7C1-6365-11C3
RadioStatus CommandRunner::apply(const command::Boot& boot)
{
    return band_.ensure(boot.band);
}

// uses-cert: stamp GOLD A18C-968B-18AC-E69E
RadioStatus CommandRunner::apply(const command::TuneFm& tune)
{
    return band_.ensure(Band::Fm).and_then(
        [&] { return tuners_.fm().tune(tune.frequency); });
}

// uses-cert: stamp GOLD 8B6F-91ED-EE1F-2CCD
RadioStatus CommandRunner::apply(const command::TuneDab& tune)
{
    return band_.ensureDabPlan().and_then(
        [&] { return tuners_.tuneDab(tune.channel); });
}

// uses-cert: stamp GOLD 2301-8742-3E97-C1B2
RadioStatus CommandRunner::apply(const command::LoadServices&)
{
    return tuners_.dab().loadServiceList();
}

// uses-cert: stamp GOLD F43D-1213-D77A-C69F
RadioStatus CommandRunner::apply(const command::StartService& start)
{
    return tuners_.startService(start.service);
}

// uses-cert: stamp GOLD EC0D-96B9-D960-8DA3
RadioStatus CommandRunner::apply(const command::StopService&)
{
    return tuners_.stopService();
}

// uses-cert: stamp GOLD DDDE-CC67-7963-FFB0
RadioStatus CommandRunner::apply(const command::Refresh&)
{
    const RadioBoot chip = band_.chip();
    if (!chip.booted) {
        return {};
    }
    return chip.band == RadioBand::Fm ? tuners_.fm().refresh()
                                      : tuners_.dab().refresh();
}

// uses-cert: stamp GOLD 1361-D4BF-8AE1-690B
RadioStatus CommandRunner::apply(const command::Shutdown&)
{
    return band_.shutdown();
}

}  // namespace radio
