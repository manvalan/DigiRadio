// uses-cert: stamp-file GOLD E945-7407-D912-4E1B
/// @file
/// The radio commands.

#include "radio/command_runner.hpp"

namespace radio {

// uses-cert: stamp GOLD A2EB-77F2-0B00-4DFA
CommandRunner::CommandRunner(const RadioParts& parts,
                             StoreState store) noexcept
    : tuners_(parts.transport, parts.loader, parts.stc),
      band_(parts.loader, tuners_, store)
{
}

// uses-cert: stamp GOLD E64E-809D-B178-F034
RadioStatus CommandRunner::run(const RadioCommand& command)
{
    return std::visit([this](const auto& each) { return apply(each); },
                      command);
}

// uses-cert: stamp GOLD 141E-5B79-F820-79FE
void CommandRunner::addReadings(RadioHealth& readings) const noexcept
{
    readings.chip = band_.chip();
    tuners_.addReadings(readings);
}

// uses-cert: stamp GOLD 244C-625E-A977-FBFD
RadioStatus CommandRunner::apply(const command::Boot& boot)
{
    return band_.ensure(boot.band);
}

// uses-cert: stamp GOLD 35A8-1541-04D2-ED47
RadioStatus CommandRunner::apply(const command::TuneFm& tune)
{
    return band_.ensure(Band::Fm).and_then(
        [&] { return tuners_.fm().tune(tune.frequency); });
}

// uses-cert: stamp GOLD C638-5AF5-6BB1-518C
RadioStatus CommandRunner::apply(const command::Shutdown&)
{
    return band_.shutdown();
}

}  // namespace radio
