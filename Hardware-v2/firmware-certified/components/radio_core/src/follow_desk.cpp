// uses-cert: stamp-file GOLD 028E-E08D-D4CE-BB97
/// @file
/// The follow desk.

#include "radio/follow_desk.hpp"

#include <algorithm>
#include <optional>

#include "radio/audio_properties.hpp"
#include "radio/si_command.hpp"

namespace radio {

namespace {

/// The first component of the service in the list.
// uses-cert: stamp GOLD F0A9-5CC1-540C-B03C
std::optional<DabServiceRef> refOf(const ServiceList& list,
                                   DabServiceId service) noexcept
{
    const auto found = std::ranges::find(list.services(), service,
                                         &DabService::serviceId);
    if (found == list.services().end() || found->componentCount == 0) {
        return std::nullopt;
    }
    return DabServiceRef{service, found->componentIds.front()};
}

}  // namespace

// uses-cert: stamp GOLD 2FEF-4AA2-0550-CB57
FollowDesk::FollowDesk(RadioDesk& desk, RadioHardware& radio,
                       IDelay& delay) noexcept
    : desk_(desk), radio_(radio), delay_(delay)
{
}

// uses-cert: stamp GOLD A7F6-19ED-5F86-5719
RadioResult<FmSignal> FollowDesk::probe(const FmFrequency& frequency)
{
    return desk_.tune(frequency).and_then([&] { return desk_.measure(); });
}

// uses-cert: stamp GOLD 3EC3-AFAB-044C-507B
RadioResult<FmSignal> FollowDesk::measure()
{
    return desk_.measure();
}

// uses-cert: stamp GOLD 6CB5-7172-24B6-1E71
RadioStatus FollowDesk::startDab(DabChannel channel)
{
    return radio_.band.ensureDabPlan().and_then(
        [&] { return radio_.tuners.beginTuneDab(channel); });
}

// uses-cert: stamp GOLD 44F2-8B00-A0FF-8522
RadioResult<TuneProgress> FollowDesk::pollDab()
{
    const auto progress = radio_.dabLink.pollStc();
    if (!progress || *progress == TuneProgress::Pending) {
        return progress;
    }
    return radio_.tuners.dab().completeTune().transform(
        [] { return TuneProgress::Done; });
}

// uses-cert: stamp GOLD FBF4-6727-086F-491B
RadioStatus FollowDesk::loadServices()
{
    return radio_.tuners.dab().loadServiceList();
}

// uses-cert: stamp GOLD 4096-6905-0354-91BA
RadioStatus FollowDesk::play(DabServiceId service)
{
    const auto& list = radio_.tuners.dab().serviceList();
    if (!list) {
        return std::unexpected(RadioError::NotReady);
    }
    const auto ref = refOf(*list, service);
    if (!ref) {
        return std::unexpected(RadioError::UnknownService);
    }
    return radio_.tuners.startService(*ref);
}

// uses-cert: stamp GOLD 2439-9190-5EE0-7CAB
RadioStatus FollowDesk::mute(AudioMute mute)
{
    const auto band = radio_.tuners.listening().band;
    if (!band) {
        return {};
    }
    TunerLink& link = *band == Band::Fm ? radio_.fmLink : radio_.dabLink;
    return link.send(setProperty(DigitalAudioProperties::mute(mute)));
}

// uses-cert: stamp GOLD C01E-9022-CD05-8354
RestoreOutcome FollowDesk::restore(const Listening& before)
{
    return desk_.restore(before);
}

// uses-cert: stamp GOLD 3383-B0C6-A718-A3BF
Listening FollowDesk::listening() const noexcept
{
    return radio_.tuners.listening();
}

// uses-cert: stamp GOLD 5288-FDBE-E0CB-ED6C
void FollowDesk::wait(core::Delay<core::ms> pause)
{
    delay_.wait(pause);
}

// uses-cert: stamp GOLD D349-6425-206D-7E6B
RadioHardware& FollowDesk::hardware() noexcept
{
    return radio_;
}

}  // namespace radio
