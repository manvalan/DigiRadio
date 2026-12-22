// uses-cert: stamp-file GOLD 0B8A-88B6-E172-D02E
/// @file
/// The radio commands.

#include "radio/command_runner.hpp"

#include <type_traits>

namespace radio {

// uses-cert: stamp GOLD A089-1514-F2EB-4005
CommandRunner::CommandRunner(RadioHardware& radio) noexcept
    : radio_(radio)
{
}

// uses-cert: stamp GOLD D8D5-5E9F-D909-2E39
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

// uses-cert: stamp GOLD 5658-C40E-DE45-166D
std::optional<ServiceList> CommandRunner::services() const noexcept
{
    return radio_.tuners.services();
}

// uses-cert: stamp GOLD 1B99-3271-CCA0-25A9
void CommandRunner::addReadings(RadioHealth& readings) const noexcept
{
    readings.chip = radio_.band.chip();
    radio_.tuners.addReadings(readings);
}

// uses-cert: stamp GOLD D9DE-6E86-C786-ED2D
RadioStatus CommandRunner::apply(const command::Boot& boot)
{
    return radio_.band.ensure(boot.band);
}

// uses-cert: stamp GOLD 82C5-B376-6AAD-0344
RadioStatus CommandRunner::apply(const command::TuneFm& tune)
{
    return radio_.band.ensure(Band::Fm).and_then(
        [&] {
        return radio_.tuners.fm().tune(tune.frequency, tune.capacitor);
    });
}

// uses-cert: stamp GOLD A83F-912F-FCA5-11BA
RadioStatus CommandRunner::apply(const command::TuneDab& tune)
{
    return radio_.band.ensureDabPlan().and_then(
        [&] {
        return radio_.tuners.tuneDab(tune.channel, tune.capacitor);
    });
}

// uses-cert: stamp GOLD F7DC-F6CF-B7D0-5EDC
RadioStatus CommandRunner::apply(const command::LoadServices&)
{
    return radio_.tuners.dab().loadServiceList();
}

// uses-cert: stamp GOLD F145-9A4D-BE7A-070F
RadioStatus CommandRunner::apply(const command::StartService& start)
{
    return radio_.tuners.startService(start.service);
}

// uses-cert: stamp GOLD 557A-30E5-1A08-30E5
RadioStatus CommandRunner::apply(const command::StopService&)
{
    return radio_.tuners.stopService();
}

// uses-cert: stamp GOLD A578-20BF-8CAE-C0CB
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

// uses-cert: stamp GOLD D201-B132-1EBF-CFC3
RadioStatus CommandRunner::apply(const command::Shutdown&)
{
    return radio_.band.shutdown();
}

}  // namespace radio
