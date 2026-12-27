// uses-cert: stamp-file GOLD 0AD2-7976-8B5F-4642
/// @file
/// The radio commands.

#include "radio/command_runner.hpp"

#include <type_traits>

namespace radio {

// uses-cert: stamp GOLD 4427-8566-126E-F87A
CommandRunner::CommandRunner(RadioHardware& radio) noexcept
    : radio_(radio)
{
}

// uses-cert: stamp GOLD 356A-06E3-C6E9-8ECB
RadioStatus CommandRunner::run(const RadioCommand& command)
{
    return std::visit(
        [this](const auto& each) -> RadioStatus {
            if constexpr (std::is_same_v<std::decay_t<decltype(each)>,
                                         command::Calibration> ||
                          std::is_same_v<std::decay_t<decltype(each)>,
                                         command::ChipProperty> ||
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

// uses-cert: stamp GOLD 0B0A-AEA3-0A1A-6F0D
RadioPublications CommandRunner::publications() const noexcept
{
    return radio_.tuners.publications();
}

// uses-cert: stamp GOLD 262D-663F-95D8-B80F
void CommandRunner::addReadings(RadioHealth& readings) const noexcept
{
    readings.chip = radio_.band.chip();
    radio_.tuners.addReadings(readings);
}

// uses-cert: stamp GOLD 233E-1193-6338-30E4
RadioStatus CommandRunner::apply(const command::Boot& boot)
{
    return radio_.band.ensure(boot.band);
}

// uses-cert: stamp GOLD 0751-59C3-9DD7-D289
RadioStatus CommandRunner::apply(const command::TuneFm& tune)
{
    return radio_.band.ensure(Band::Fm).and_then(
        [&] {
        return radio_.tuners.fm().tune(tune.frequency, tune.capacitor);
    });
}

// uses-cert: stamp GOLD 6875-06B4-24EB-8EC2
RadioStatus CommandRunner::apply(const command::TuneDab& tune)
{
    return radio_.band.ensureDabPlan().and_then(
        [&] {
        return radio_.tuners.tuneDab(tune.channel, tune.capacitor);
    });
}

// uses-cert: stamp GOLD 04DF-47B2-CC58-A892
RadioStatus CommandRunner::apply(const command::LoadServices&)
{
    return radio_.tuners.dab().loadServiceList();
}

// uses-cert: stamp GOLD F29A-FCD4-211D-655B
RadioStatus CommandRunner::apply(const command::StartService& start)
{
    return radio_.tuners.startService(start.service);
}

// uses-cert: stamp GOLD 299E-8D68-CC22-389F
RadioStatus CommandRunner::apply(const command::StopService&)
{
    return radio_.tuners.stopService();
}

// uses-cert: stamp GOLD 62B3-B397-22FB-C38E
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

// uses-cert: stamp GOLD 5E41-A46A-E4B5-AEF1
RadioStatus CommandRunner::apply(const command::Shutdown&)
{
    return radio_.band.shutdown();
}

}  // namespace radio
