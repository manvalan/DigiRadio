// uses-cert: stamp-file GOLD 0699-DB5A-BDB1-03D1
/// @file
/// Composition of the services: the glue adapters and the groups, built in
/// the order of the approved recipe (composizione-servizi.md, section 10).
#include "services_wiring.hpp"

#include <array>
#include <variant>

namespace firmware {

namespace {

/// Why the radio did not tune, as the services say it.
// uses-cert: stamp GOLD 0A3F-67E7-D022-2494
svc::TuneError tuneErrorOf(api::PortFailure failure) noexcept
{
    switch (failure) {
    case api::PortFailure::AnalogOff:
        return svc::TuneError::AnalogOff;
    case api::PortFailure::Timeout:
        return svc::TuneError::Timeout;
    case api::PortFailure::Unavailable:
    case api::PortFailure::NotBooted:
    case api::PortFailure::Busy:
        return svc::TuneError::NotReady;
    default:
        return svc::TuneError::Rejected;
    }
}

}  // namespace

// uses-cert: stamp GOLD 840F-027F-ED30-0ACA
void SourceWait::wait(core::Delay<core::ms> time)
{
    delay_.wait(time);
}

// uses-cert: stamp GOLD 0070-7362-B53D-FA60
std::expected<void, svc::TuneError> TunerTarget::tune(
    const svc::TuneTarget& target)
{
    if (const auto* dab = std::get_if<svc::DabTarget>(&target)) {
        return tuneDab(*dab);
    }
    const auto* frequency =
        std::get_if<core::Frequency<core::kHz>>(&target);
    if (frequency == nullptr) {
        return std::unexpected(svc::TuneError::Rejected);
    }
    api::TuneRequest asked{.band = api::TunerBand::Fm};
    asked.frequencyKhz = frequency->value();
    return request(asked);
}

// uses-cert: stamp GOLD 80DC-EF4C-A0ED-59A3
std::expected<void, svc::TuneError> TunerTarget::request(
    const api::TuneRequest& asked)
{
    const auto tuned = tuner_.tune(asked);
    if (!tuned) {
        return std::unexpected(tuneErrorOf(tuned.error()));
    }
    return {};
}

// uses-cert: stamp GOLD 86A0-C3C7-9256-0188
std::expected<void, svc::TuneError> TunerTarget::tuneDab(
    const svc::DabTarget& target)
{
    api::TuneRequest asked{.band = api::TunerBand::Dab};
    asked.freqIndex = target.channel.index().value();
    const auto tuned = request(asked);
    if (!tuned || !target.serviceId || !target.componentId) {
        return tuned;
    }
    const auto played =
        tuner_.play({*target.serviceId, *target.componentId});
    if (!played) {
        return std::unexpected(tuneErrorOf(played.error()));
    }
    return {};
}

// uses-cert: stamp GOLD 9E53-0813-8EB0-FD17
std::expected<void, svc::SourceError> NoSourceProfile::apply(
    svc::AudioSource)
{
    return {};
}

// uses-cert: stamp GOLD D963-090D-BBF2-C143
void ServicesHealthBridge::bind(const boot::IHealthSection& section) noexcept
{
    section_.store(&section);
}

// uses-cert: stamp GOLD 8DDE-DA1B-73FC-7064
boot::SectionName ServicesHealthBridge::name() const
{
    return boot::SectionName::fixed("services");
}

// uses-cert: stamp GOLD A14E-C995-0203-EBBF
std::optional<boot::SectionValue> ServicesHealthBridge::renderValue() const
{
    const boot::IHealthSection* section = section_.load();
    if (section == nullptr) {
        return std::nullopt;
    }
    return section->renderValue();
}

// uses-cert: stamp GOLD 418E-9C60-62F6-56EA
LibrarySide::LibrarySide(boot_shell::IEspNvsApi& nvs)
    : values(nvs),
      legacy(nvs),
      stations(values),
      migration(values, legacy, stations),
      watch(migration),
      reloader(watch),
      playback(values)
{
}

// uses-cert: stamp GOLD F9E6-6B7F-E436-AEC2
ListeningAdapters::ListeningAdapters(const ServicesSideParts& parts,
                                     const svc::IPlaybackView& view) noexcept
    : wait(parts.delay),
      tuner(parts.tuner),
      chosen(view),
      cycle(parts.analog)
{
}

/// The selector starts on FM; the resume then asks for the saved source.
// uses-cert: stamp GOLD 73AD-7526-8158-D085
ListeningSide::ListeningSide(const ServicesSideParts& parts,
                             svc_shell::LockedPlaybackMemory& playback)
    : adapters(parts, playback),
      selector(svc::SourcePorts{parts.route, parts.mute, parts.analog,
                                adapters.wait, parts.volume, adapters.chosen,
                                adapters.profile},
               svc::AudioSource::Fm),
      resumed(selector, playback),
      resume(svc::ResumePorts{playback, parts.volume, resumed,
                              adapters.tuner, adapters.cycle}),
      standby(selector, adapters.cycle)
{
}

namespace {

/// The works in the order of the loop. A list of this size is never refused.
// uses-cert: stamp GOLD EE21-E86F-854E-AD53
boot::PeriodicList listOf(core::IPeriodic& reloader, ServiceJobs& jobs)
{
    const auto works = std::to_array<core::IPeriodic*>(
        {&reloader, &jobs.write, &jobs.resumeJob, &jobs.sync});
    static_assert(std::tuple_size_v<decltype(works)> <=
                  boot::kMaxPeriodicJobs);
    return *boot::PeriodicList::make(works);
}

}  // namespace

// uses-cert: stamp GOLD 7946-E7B4-1D22-5CA4
ServiceJobs::ServiceJobs(LibrarySide& library, ListeningSide& listening)
    : write(library.playback),
      resumeJob(listening.resume),
      sync(listening.selector, resumeJob),
      list(listOf(library.reloader, *this))
{
}

// uses-cert: stamp GOLD 9C89-F7C2-3447-9C35
ServicesSections::ServicesSections(const LibrarySide& library,
                                   const ListeningSide& listening,
                                   const ServiceJobs& jobs)
    : stations(library.stations, library.migration, library.watch),
      playback(library.playback, jobs.resumeJob),
      source(listening.selector, listening.standby, jobs.sync),
      group(boot::GroupHealthSection::make(
          boot::SectionName::fixed("services"),
          std::to_array<const boot::IHealthSection*>(
              {&stations, &playback, &source})))
{
}

// uses-cert: stamp GOLD 12A4-7210-A173-AF9C
ServicesSide::ServicesSide(const ServicesSideParts& parts)
    : library(parts.nvs),
      listening(parts, library.playback),
      jobs(library, listening),
      sections(library, listening, jobs)
{
}

// uses-cert: stamp GOLD 68B8-486C-189C-ECBF
compose::BootReport loadServices(ServicesSide& side)
{
    return compose::ServicesBoot{
        {side.library.watch, side.library.playback}}
        .run();
}

}  // namespace firmware
