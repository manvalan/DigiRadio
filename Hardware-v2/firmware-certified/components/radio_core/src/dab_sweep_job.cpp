// uses-cert: stamp-file GOLD DBB2-A247-B665-30E1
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

/// The entry of the list for a service of an ensemble.
// uses-cert: stamp GOLD 2F9A-9923-EC52-ADC1
FoundDab foundIn(const DabChannel& channel, const DabService& service,
                 DabEnsembleId ensemble) noexcept
{
    return {channel, service.serviceId, service.componentIds.front(),
            StationText::fitted(service.name()), ensemble};
}

}  // namespace

// uses-cert: stamp GOLD DBE0-E872-8D5D-43B1
DabSweepJob::DabSweepJob(const ScanContext& context,
                         const ScanRequest& request) noexcept
    : context_(context),
      ensemble_(context.radio.dabLink),
      request_(request),
      budget_{context.clock.now() + request.budget}
{
}

// uses-cert: stamp GOLD 03FA-6761-42D3-301E
StepStatus DabSweepJob::step()
{
    if (budget_.isSpent(context_.clock.now())) {
        return ScanStep::Partial;
    }
    return cursor_.since ? await() : open();
}

// uses-cert: stamp GOLD 008F-2132-07AD-1142
void DabSweepJob::abort() noexcept
{
    cursor_.since.reset();
}

// uses-cert: stamp GOLD 2A43-34B4-37CA-1441
ScanTally DabSweepJob::tally() const noexcept
{
    return {.steps = cursor_.channel, .match = match_};
}

// uses-cert: stamp GOLD B163-59EC-15B5-2B76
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
    cursor_.since = context_.clock.now();
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD 528C-FF87-A704-000F
StepStatus DabSweepJob::await()
{
    DabTuner& tuner = context_.radio.tuners.dab();
    if (isLost(tuner.refreshServiceList())) {
        return ScanStep::Failed;
    }
    const auto& list = tuner.serviceList();
    if (list && !list->services().empty()) {
        return publish(*list);
    }
    if (context_.clock.now() >= *cursor_.since + kServiceListWait) {
        return next();
    }
    context_.delay.wait(kScanPollPeriod);
    return ScanStep::Continue;
}

// uses-cert: stamp GOLD 13BD-9938-4DF1-4FCD
StepStatus DabSweepJob::publish(const ServiceList& list)
{
    const auto channel = DabChannel::fromIndex(cursor_.channel);
    const DabEnsembleInfo info =
        ensemble_.read().value_or(DabEnsembleInfo{});
    for (const DabService& service : list.services()) {
        if (!isListed(service)) {
            continue;
        }
        const StepStatus taken = take(foundIn(*channel, service, info.id));
        if (taken != ScanStep::Continue) {
            return taken;
        }
    }
    return next();
}

// uses-cert: stamp GOLD 691D-69F0-324B-1244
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

// uses-cert: stamp GOLD 1B81-A1F4-37BF-33FF
StepStatus DabSweepJob::next()
{
    cursor_.since.reset();
    ++cursor_.channel;
    context_.box.progress(core::Ratio<core::percent>{static_cast<std::int32_t>(
        cursor_.channel * kScanWholePercent / kDabChannelCount)});
    return cursor_.channel < channelsOf(request_) ? ScanStep::Continue
                                                  : ScanStep::Done;
}

}  // namespace radio
