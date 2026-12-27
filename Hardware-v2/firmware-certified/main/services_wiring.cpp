// uses-cert: stamp-file GOLD 47DE-F27F-A90B-3E78
/// @file
/// Composition of the services: the glue adapters and the groups, built in
/// the order of the approved recipe (composizione-servizi.md, section 10).
#include "services_wiring.hpp"

#include <algorithm>
#include <array>
#include <variant>

#include "services_constants.hpp"

namespace firmware {

namespace {

/// Why the service of a tuned ensemble did not play: with the radio on the
/// channel, anything but a busy radio or a supply that went off means the
/// station is not there.
// uses-cert: stamp GOLD 90BF-337F-22FB-F788
svc::TuneError playErrorOf(api::PortFailure failure) noexcept
{
    switch (failure) {
    case api::PortFailure::AnalogOff:
        return svc::TuneError::AnalogOff;
    case api::PortFailure::Busy:
        return svc::TuneError::NotReady;
    default:
        return svc::TuneError::Rejected;
    }
}

/// Why the radio did not tune, as the services say it. A radio that is
/// there and cannot is refusing, so that the restore gives up in the end.
// uses-cert: stamp GOLD EAEC-E180-0B04-0913
svc::TuneError tuneErrorOf(api::PortFailure failure) noexcept
{
    switch (failure) {
    case api::PortFailure::AnalogOff:
        return svc::TuneError::AnalogOff;
    case api::PortFailure::Timeout:
        return svc::TuneError::Timeout;
    case api::PortFailure::NotBooted:
        return svc::TuneError::NotReady;
    case api::PortFailure::Busy:
        return svc::TuneError::Busy;
    default:
        return svc::TuneError::Rejected;
    }
}

/// The band and channel of a target; Rejected for one with neither.
// uses-cert: stamp GOLD 0633-B89E-D337-302E
std::expected<api::TuneRequest, svc::TuneError> requestOf(
    const svc::TuneTarget& target)
{
    api::TuneRequest asked{.band = api::TunerBand::Dab};
    if (const auto* dab = std::get_if<svc::DabTarget>(&target)) {
        asked.freqIndex = dab->channel.index().value();
        return asked;
    }
    const auto* frequency =
        std::get_if<core::Frequency<core::kHz>>(&target);
    if (frequency == nullptr) {
        return std::unexpected(svc::TuneError::Rejected);
    }
    asked.band = api::TunerBand::Fm;
    asked.frequencyKhz = frequency->value();
    return asked;
}

/// Whether two requests ask for the same place.
// uses-cert: stamp GOLD 7376-1C6D-B138-8697
bool samePlace(const api::TuneRequest& one,
               const api::TuneRequest& other) noexcept
{
    return one.band == other.band && one.freqIndex == other.freqIndex &&
           one.frequencyKhz == other.frequencyKhz;
}

/// Whether the radio says it is on the place asked.
// uses-cert: stamp GOLD 3B46-5155-8EA4-1923
bool isOn(const api::TunerStatusView& now,
          const api::TuneRequest& asked) noexcept
{
    if (!now.booted || now.band != asked.band) {
        return false;
    }
    if (asked.band == api::TunerBand::Dab) {
        return now.dab && now.dab->signal.freqIndex == asked.freqIndex;
    }
    return now.fm && now.fm->signal.frequencyKhz == asked.frequencyKhz;
}

/// The programme a target names, if it names one.
// uses-cert: stamp GOLD EB4E-7CF0-5729-9824
std::optional<api::PlayRequest> programmeOf(
    const svc::TuneTarget& target) noexcept
{
    const auto* dab = std::get_if<svc::DabTarget>(&target);
    if (dab == nullptr || !dab->serviceId || !dab->componentId) {
        return std::nullopt;
    }
    return api::PlayRequest{*dab->serviceId, *dab->componentId};
}

}  // namespace

// uses-cert: stamp GOLD 8836-7E51-EE05-2241
std::expected<void, svc::TuneError> TunerTarget::tune(
    const svc::TuneTarget& target)
{
    const auto asked = requestOf(target);
    if (!asked) {
        return std::unexpected(asked.error());
    }
    const auto now = tuner_.status();
    if (!now) {
        return std::unexpected(svc::TuneError::NotReady);
    }
    if (now->scanning) {
        // The wait for the scan replaces a tune noted before it.
        pending_.reset();
        return std::unexpected(svc::TuneError::Busy);
    }
    if (!isOn(*now, *asked)) {
        return reach(target, *asked);
    }
    pending_.reset();
    return playProgramme(target);
}

/// A radio on a channel, with no tune of this target under way, was put
/// there by the person or by the scan giving back what played: it stays.
// uses-cert: stamp GOLD 5CEE-9D0E-9639-56BC
std::expected<void, svc::TuneError> TunerTarget::rejoin(
    const svc::TuneTarget& target)
{
    const auto now = tuner_.status();
    if (now && !now->scanning && now->booted && !pending_) {
        return {};
    }
    return tune(target);
}

/// The programme of a DAB target is played by a later call.
// uses-cert: stamp GOLD D911-C139-2616-E336
std::expected<void, svc::TuneError> TunerTarget::reach(
    const svc::TuneTarget& target, const api::TuneRequest& asked)
{
    const auto approached = approach(asked);
    if (!approached) {
        return approached;
    }
    if (programmeOf(target)) {
        return std::unexpected(svc::TuneError::NotReady);
    }
    pending_.reset();
    return {};
}

// uses-cert: stamp GOLD D787-ACEB-A9DF-742D
std::expected<void, svc::TuneError> TunerTarget::approach(
    const api::TuneRequest& asked)
{
    if (!pending_ || !samePlace(pending_->asked, asked)) {
        pending_ = Pending{asked, std::nullopt};
        return std::unexpected(svc::TuneError::NotReady);
    }
    if (!pending_->waitLeft) {
        return submit(asked);
    }
    if (--*pending_->waitLeft > 0) {
        return std::unexpected(svc::TuneError::NotReady);
    }
    pending_.reset();
    return std::unexpected(svc::TuneError::Timeout);
}

/// A tune that answered, or is still running, is waited for; a refused one
/// is asked again by a later call.
// uses-cert: stamp GOLD C09D-40FA-3DFB-2E59
std::expected<void, svc::TuneError> TunerTarget::submit(
    const api::TuneRequest& asked)
{
    pending_->waitLeft = kResumeTuneWaitCalls;
    const auto tuned = tuner_.tune(asked);
    if (tuned) {
        return {};
    }
    if (tuned.error() == api::PortFailure::Timeout) {
        return std::unexpected(svc::TuneError::NotReady);
    }
    pending_.reset();
    return std::unexpected(tuneErrorOf(tuned.error()));
}

// uses-cert: stamp GOLD 3414-2343-CB8F-ADFB
std::expected<void, svc::TuneError> TunerTarget::playProgramme(
    const svc::TuneTarget& target)
{
    const auto programme = programmeOf(target);
    if (!programme) {
        return {};
    }
    const auto played = tuner_.play(*programme);
    if (!played) {
        return std::unexpected(playErrorOf(played.error()));
    }
    return {};
}

// uses-cert: stamp GOLD A706-14D5-2D5D-41CA
std::expected<void, svc::SourceError> NoSourceProfile::apply(
    svc::AudioSource)
{
    return {};
}

// uses-cert: stamp GOLD 7F65-7A59-03FD-D13D
void ServicesHealthBridge::bind(const boot::IHealthSection& section) noexcept
{
    section_.store(&section);
}

// uses-cert: stamp GOLD 5A6A-C54B-F74E-DD42
boot::SectionName ServicesHealthBridge::name() const
{
    return boot::SectionName::fixed("services");
}

// uses-cert: stamp GOLD 7B69-A176-EF97-05CF
std::optional<boot::SectionValue> ServicesHealthBridge::renderValue() const
{
    const boot::IHealthSection* section = section_.load();
    if (section == nullptr) {
        return std::nullopt;
    }
    return section->renderValue();
}

// uses-cert: stamp GOLD 4E5B-76ED-EFCA-C65F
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

// uses-cert: stamp GOLD 84E0-FD12-A3D5-C33F
ListeningAdapters::ListeningAdapters(const ServicesSideParts& parts,
                                     const svc::IPlaybackView& view) noexcept
    : tuner(parts.tuner),
      chosen(view),
      cycle(parts.analog)
{
}

/// The selector starts on FM; the resume then asks for the saved source.
// uses-cert: stamp GOLD A482-EC40-E48B-3C23
ListeningSide::ListeningSide(const ServicesSideParts& parts,
                             svc_shell::LockedPlaybackMemory& playback)
    : adapters(parts, playback),
      selector(svc::SourcePorts{parts.route, parts.mute, parts.analog,
                                adapters.switching, parts.volume,
                                adapters.chosen, adapters.profile},
               svc::AudioSource::Fm),
      resumed(selector, playback),
      ramp(parts.volume),
      resume(svc::ResumePorts{playback, parts.volume, resumed,
                              adapters.tuner, adapters.cycle, ramp}),
      standby(selector, adapters.cycle)
{
}

namespace {

/// The works in the order of the loop. A list of this size is never refused.
// uses-cert: stamp GOLD E204-79D0-7932-6A82
boot::PeriodicList listOf(core::IPeriodic& reloader, core::IPeriodic& ramp,
                          ServiceJobs& jobs, core::IPeriodic& sound)
{
    const auto works = std::to_array<core::IPeriodic*>(
        {&reloader, &jobs.write, &jobs.resumeJob, &ramp, &jobs.sync,
         &sound});
    static_assert(std::tuple_size_v<decltype(works)> <=
                  boot::kMaxPeriodicJobs);
    return *boot::PeriodicList::make(works);
}

}  // namespace

// uses-cert: stamp GOLD 564A-6696-7B51-73FA
ServiceJobs::ServiceJobs(LibrarySide& library, ListeningSide& listening,
                         core::IPeriodic& sound)
    : write(library.playback),
      resumeJob(listening.resume),
      sync(listening.selector, resumeJob),
      list(listOf(library.reloader, listening.ramp, *this, sound))
{
}

// uses-cert: stamp GOLD DE9D-3544-A6E0-C9CB
ServicesSections::ServicesSections(const LibrarySide& library,
                                   const ListeningSide& listening,
                                   const ServiceJobs& jobs,
                                   const boot::IHealthSection& sound)
    : stations(library.stations, library.migration, library.watch),
      playback(library.playback, jobs.resumeJob),
      source(listening.selector, listening.standby, jobs.sync),
      group(boot::GroupHealthSection::make(
          boot::SectionName::fixed("services"),
          std::to_array<const boot::IHealthSection*>(
              {&stations, &playback, &source, &sound})))
{
}

// uses-cert: stamp GOLD 3CFC-79F3-D151-330A
ServicesSide::ServicesSide(const ServicesSideParts& parts)
    : library(parts.nvs),
      listening(parts, library.playback),
      sound(library.values, parts.sound),
      jobs(library, listening, sound.keeper),
      sections(library, listening, jobs, sound.keeper)
{
}

// uses-cert: stamp GOLD 7EF6-7795-8FE7-2E1D
compose::BootReport loadServices(ServicesSide& side)
{
    return compose::ServicesBoot{
        {side.library.watch, side.library.playback}}
        .run();
}

}  // namespace firmware
