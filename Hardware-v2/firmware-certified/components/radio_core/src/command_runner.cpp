// uses-cert: stamp-file GOLD 23EE-8B3D-6C0F-E751
/// @file
/// The radio commands.

#include "radio/command_runner.hpp"

namespace radio {

// uses-cert: stamp GOLD 715A-D6E1-B016-B8FD
CommandRunner::CommandRunner(const RadioParts& parts,
                             StoreState store) noexcept
    : tuners_(parts.transport, parts.loader, parts.stc),
      band_(parts.loader, tuners_, store)
{
}

// uses-cert: stamp GOLD 0356-2D72-9794-BDBF
RadioStatus CommandRunner::run(const RadioCommand& command)
{
    return std::visit([this](const auto& each) { return apply(each); },
                      command);
}

// uses-cert: stamp GOLD 0D12-C7B4-AD95-3F27
void CommandRunner::addReadings(RadioHealth& readings) const noexcept
{
    readings.chip = band_.chip();
    tuners_.addReadings(readings);
}

// uses-cert: stamp GOLD 9697-EB92-6CB2-8BDF
RadioStatus CommandRunner::apply(const command::Boot& boot)
{
    return band_.ensure(boot.band);
}

// uses-cert: stamp GOLD 9D95-AE90-0BD8-A1B7
RadioStatus CommandRunner::apply(const command::Shutdown&)
{
    return band_.shutdown();
}

}  // namespace radio
