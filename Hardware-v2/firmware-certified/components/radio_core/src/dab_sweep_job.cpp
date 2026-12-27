// uses-cert: stamp-file GOLD A10F-7158-B80A-97FE
/// @file
/// The sweep of the Band III.

#include "radio/dab_sweep_job.hpp"

#include <algorithm>

namespace radio {

namespace {

/// Whether the chip cannot be talked to any more.
// uses-cert: stamp GOLD 331C-5C1C-BF55-4ADA
bool isLost(const RadioStatus& status) noexcept
{
    return !status && (status.error() == RadioError::ChipMute ||
                       status.error() == RadioError::Bus);
}

/// Whether the tuned channel carries an ensemble worth reading.
// uses-cert: stamp GOLD F40F-AE14-5471-230A
bool isReceived(const std::optional<DabSignal>& signal) noexcept
{
    return signal && signal->lock.validity == SignalValidity::Valid &&
           signal->fic.quality.value() >= kScanMinFicPercent;
}

/// Channels a request examines.
// uses-cert: stamp GOLD 4076-9CBD-8CB5-D6D2
std::size_t channelsOf(const ScanRequest& request) noexcept
{
    if (request.kind != ScanKind::Find) {
        return kDabChannelCount;
    }
    return std::min<std::size_t>(request.limit.value(), kDabChannelCount);
}

/// Whether a service goes in the list: a programme with a component to
/// play. Data services (EPG, SPI) are left out.
// uses-cert: stamp GOLD 59A4-A679-D1DF-F9BC
bool isListed(const DabService& service) noexcept
{
    return service.componentCount > 0 &&
           service.kind() == DabServiceKind::Audio;
}

/// The entry of a channel completed with one of its services.
// uses-cert: stamp GOLD 1C1F-8DB8-D5AE-F489
FoundDab withService(FoundDab entry, const DabService& service) noexcept
{
    entry.serviceId = service.serviceId;
    entry.componentId = service.componentIds.front();
    entry.name = StationText::fitted(service.name());
    return entry;
}

}  // namespace

// uses-cert: stamp GOLD B726-AFEA-B616-2590
DabSweepJob::DabSweepJob(const ScanContext& context,
                         const ScanRequest& request) noexcept
    : context_(context),
      ensemble_(context.radio.dabLink),
      request_(request),
      budget_{context.clock.now() + request.budget}
{
}

// uses-cert: stamp GOLD E48A-783C-B819-5726
StepStatus DabSweepJob::step()
{
    if (budget_.isSpent(context_.clock.now())) {
        return ScanStep::Partial;
    }
    return cursor_.wait ? await() : open();
}

// uses-cert: stamp GOLD 9B2C-9A71-8862-F070
void DabSweepJob::abort() noexcept
{
    cursor_.wait.reset();
}

// uses-cert: stamp GOLD 87A3-6500-0047-BA9E
ScanTally DabSweepJob::tally() const noexcept
{
    return {.steps = cursor_.channel, .match = match_};
}

// uses-cert: stamp GOLD 21CB-559F-A741-7367
StepStatus DabSweepJob::open()
{
    const auto channel = DabChannel::fromIndex(cursor_.channel);
    const RadioStatus tuned = context_.radio.tuners.tuneDab(*channel);
    if (isLost(tuned)) {
        return ScanStep::Failed;
    }
    if (!tuned || !isReceived(context_.radio.tuners.dab().signal())) {
        return next();
    }
    cursor_.wait.emplace(context_.clock.now());
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD 8FCB-C923-6766-2DEC
StepStatus DabSweepJob::await()
{
    DabTuner& tuner = context_.radio.tuners.dab();
    if (isLost(tuner.refreshServiceList())) {
        return ScanStep::Failed;
    }
    const auto& list = tuner.serviceList();
    const core::Instant<core::ms> now = context_.clock.now();
    cursor_.wait->note(list, now);
    const ListWait end = cursor_.wait->verdict(now);
    if (end == ListWait::Waiting) {
        context_.delay.wait(kScanPollPeriod);
        return ScanStep::Continue;
    }
    if (!list) {
        return next();
    }
    return publish(*list, end);
}

// uses-cert: stamp GOLD E132-DDFE-8281-5ADD
StepStatus DabSweepJob::publish(const ServiceList& list, ListWait end)
{
    const FoundDab entry = channelEntry(end);
    for (const DabService& service : list.services()) {
        if (!isListed(service)) {
            continue;
        }
        const StepStatus taken = take(withService(entry, service));
        if (taken != ScanStep::Continue) {
            return taken;
        }
    }
    return next();
}

// uses-cert: stamp GOLD 2AA8-BD8E-494D-DBC3
FoundDab DabSweepJob::channelEntry(ListWait end)
{
    const DabEnsembleInfo info =
        ensemble_.read().value_or(DabEnsembleInfo{});
    return {.channel = *DabChannel::fromIndex(cursor_.channel),
            .ensemble = info.id,
            .list = end};
}

// uses-cert: stamp GOLD 5589-F492-6977-A24F
StepStatus DabSweepJob::take(const FoundDab& service)
{
    context_.box.add(service);
    const std::size_t place = cursor_.listed++;
    if (request_.kind != ScanKind::Find ||
        !service.name.contains(request_.name)) {
        return ScanStep::Continue;
    }
    match_ = place;
    const DabServiceRef wanted{service.serviceId, service.componentId};
    return context_.radio.tuners.startService(wanted) ? ScanStep::Done
                                                      : ScanStep::Failed;
}

// uses-cert: stamp GOLD 3815-C601-EA81-E3F6
StepStatus DabSweepJob::next()
{
    cursor_.wait.reset();
    ++cursor_.channel;
    context_.box.progress(core::Ratio<core::percent>{static_cast<std::int32_t>(
        cursor_.channel * kScanWholePercent / kDabChannelCount)});
    return cursor_.channel < channelsOf(request_) ? ScanStep::Continue
                                                  : ScanStep::Done;
}

}  // namespace radio
