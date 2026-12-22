// uses-cert: stamp-file GOLD F210-447C-7657-7539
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
// uses-cert: stamp GOLD B02E-F25E-104C-DF2A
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

// uses-cert: stamp GOLD 6568-68B4-3CFF-F098
FollowDesk::FollowDesk(RadioDesk& desk, RadioHardware& radio,
                       IDelay& delay) noexcept
    : desk_(desk), radio_(radio), delay_(delay)
{
}

// uses-cert: stamp GOLD 0A24-6D05-CDEC-B0CE
RadioResult<FmSignal> FollowDesk::probe(const FmFrequency& frequency)
{
    return desk_.tune(frequency).and_then([&] { return desk_.measure(); });
}

// uses-cert: stamp GOLD B4C7-4177-858D-ACA2
RadioResult<FmSignal> FollowDesk::measure()
{
    return desk_.measure();
}

// uses-cert: stamp GOLD DC5D-E58D-0D86-DA21
RadioStatus FollowDesk::startDab(DabChannel channel)
{
    return radio_.band.ensureDabPlan().and_then(
        [&] { return radio_.tuners.beginTuneDab(channel); });
}

// uses-cert: stamp GOLD EF1E-FE95-3856-FBF4
RadioResult<TuneProgress> FollowDesk::pollDab()
{
    const auto progress = radio_.dabLink.pollStc();
    if (!progress || *progress == TuneProgress::Pending) {
        return progress;
    }
    return radio_.tuners.dab().completeTune().transform(
        [] { return TuneProgress::Done; });
}

// uses-cert: stamp GOLD 8197-991E-1ED9-5042
RadioStatus FollowDesk::loadServices()
{
    return radio_.tuners.dab().loadServiceList();
}

// uses-cert: stamp GOLD BC89-7AAB-0FDC-23D3
RadioStatus FollowDesk::play(DabServiceId service)
{
    const auto list = radio_.tuners.dab().serviceList();
    if (!list) {
        return std::unexpected(RadioError::NotReady);
    }
    const auto ref = refOf(*list, service);
    if (!ref) {
        return std::unexpected(RadioError::UnknownService);
    }
    return radio_.tuners.startService(*ref);
}

// uses-cert: stamp GOLD AAE1-B934-B65E-EA1E
RadioStatus FollowDesk::mute(AudioMute mute)
{
    const auto band = radio_.tuners.listening().band;
    if (!band) {
        return {};
    }
    TunerLink& link = *band == Band::Fm ? radio_.fmLink : radio_.dabLink;
    return link.send(setProperty(DigitalAudioProperties::mute(mute)));
}

// uses-cert: stamp GOLD 283D-BBEC-32E6-19B2
RestoreOutcome FollowDesk::restore(const Listening& before)
{
    return desk_.restore(before);
}

// uses-cert: stamp GOLD 95FA-AB45-870B-23CE
Listening FollowDesk::listening() const noexcept
{
    return radio_.tuners.listening();
}

// uses-cert: stamp GOLD B8EE-8EC0-70CA-B908
void FollowDesk::wait(core::Delay<core::ms> pause)
{
    delay_.wait(pause);
}

// uses-cert: stamp GOLD F921-A68F-1CF6-66D7
RadioHardware& FollowDesk::hardware() noexcept
{
    return radio_;
}

}  // namespace radio
