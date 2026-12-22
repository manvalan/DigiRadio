// uses-cert: stamp-file GOLD 981D-A7F9-9C06-ABAE
/// @file
/// The radio commands.

#include "radio/command_runner.hpp"

#include <type_traits>

namespace radio {

// uses-cert: stamp GOLD 1772-C68E-AFE6-1D27
CommandRunner::CommandRunner(RadioHardware& radio) noexcept
    : radio_(radio)
{
}

// uses-cert: stamp GOLD C94D-7D8A-AEFC-E36C
RadioStatus CommandRunner::run(const RadioCommand& command)
{
    return std::visit(
        [this](const auto& each) -> RadioStatus {
            if constexpr (std::is_same_v<std::decay_t<decltype(each)>,
                                         command::Calibration> ||
                          command::kIsScanCommand<
                              std::decay_t<decltype(each)>>) {
                // The service gives these to the long operations.
                return std::unexpected(RadioError::BadArgument);
            } else {
                return apply(each);
            }
        },
        command);
}

// uses-cert: stamp GOLD 090E-71D7-A4C1-B2E5
RadioPublications CommandRunner::publications() const noexcept
{
    return radio_.tuners.publications();
}

// uses-cert: stamp GOLD 8D52-883D-A4B5-C980
void CommandRunner::addReadings(RadioHealth& readings) const noexcept
{
    readings.chip = radio_.band.chip();
    radio_.tuners.addReadings(readings);
}

// uses-cert: stamp GOLD F626-4146-29F3-97A6
RadioStatus CommandRunner::apply(const command::Boot& boot)
{
    return radio_.band.ensure(boot.band);
}

// uses-cert: stamp GOLD 85D4-1F4C-1353-6C21
RadioStatus CommandRunner::apply(const command::TuneFm& tune)
{
    return radio_.band.ensure(Band::Fm).and_then(
        [&] {
        return radio_.tuners.fm().tune(tune.frequency, tune.capacitor);
    });
}

// uses-cert: stamp GOLD 742B-9690-5B25-0D60
RadioStatus CommandRunner::apply(const command::TuneDab& tune)
{
    return radio_.band.ensureDabPlan().and_then(
        [&] {
        return radio_.tuners.tuneDab(tune.channel, tune.capacitor);
    });
}

// uses-cert: stamp GOLD 2AB4-060B-30C1-EF76
RadioStatus CommandRunner::apply(const command::LoadServices&)
{
    return radio_.tuners.dab().loadServiceList();
}

// uses-cert: stamp GOLD C86E-0BC3-26C9-B73E
RadioStatus CommandRunner::apply(const command::StartService& start)
{
    return radio_.tuners.startService(start.service);
}

// uses-cert: stamp GOLD B24F-1867-7098-DFBF
RadioStatus CommandRunner::apply(const command::StopService&)
{
    return radio_.tuners.stopService();
}

// uses-cert: stamp GOLD 4620-7F62-D524-E352
RadioStatus CommandRunner::apply(const command::Refresh&)
{
    const RadioBoot chip = radio_.band.chip();
    if (chip.run != ChipRun::Booted) {
        return {};
    }
    if (chip.band == Band::Fm) {
        return radio_.tuners.fm().refresh();
    }
    return radio_.tuners.dab().refresh().and_then(
        [&] { return radio_.tuners.dab().refreshServiceList(); });
}

// uses-cert: stamp GOLD 6DD2-F531-9ADD-16C2
RadioStatus CommandRunner::apply(const command::Shutdown&)
{
    return radio_.band.shutdown();
}

}  // namespace radio
