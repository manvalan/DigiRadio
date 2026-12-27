// uses-cert: stamp-file GOLD 177D-4630-CE66-A3B0
/// @file
/// The facts of the decision of the sleep.
#include "composition/sleep_facts_source.hpp"

#include "power/external_power.hpp"

namespace composition {

namespace {

/// Only a Valid image in otadata is confirmed.
// uses-cert: stamp GOLD A524-A986-1DB8-37B4
boot::ImageTrust trustOf(boot::BootImageState state) noexcept
{
    return state == boot::BootImageState::Valid ? boot::ImageTrust::Confirmed
                                                : boot::ImageTrust::OnTrial;
}

}  // namespace

// uses-cert: stamp GOLD 72BC-FCB7-BD4F-C695
SleepFactsSource::SleepFactsSource(const SleepFactsPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD 6908-7817-6699-9ACB
power::SleepFacts SleepFactsSource::read(core::Instant<core::ms> now) const
{
    const auto round = ports_.power.report();
    const power::PowerReport last = round.value_or(power::PowerReport{});
    power::SleepFacts facts;
    facts.image = trustOf(ports_.image.runningState());
    facts.ota = ports_.ota.activity();
    facts.storage = ports_.fs.formatting() ? power::StorageActivity::Writing
                                           : power::StorageActivity::Quiet;
    facts.battery = last.battery;
    facts.alert = last.status.alert;
    facts.alarmIn = ports_.alarms.nextIn(now);
    facts.supply = power::externalPowerOf(last.status, now);
    return facts;
}

}  // namespace composition
