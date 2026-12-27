// uses-cert: stamp-file GOLD 16DC-BCF5-8383-E1A7
/// @file
/// The tuners of the service.

#include "radio/radio_tuners.hpp"

#include <algorithm>
#include <span>

namespace radio {

namespace {

/// Whether the list has that component of that service.
// uses-cert: stamp GOLD 368F-2CFA-C921-EB9E
bool isListed(const ServiceList& list, const DabServiceRef& wanted)
{
    return std::ranges::any_of(list.services(), [&](const DabService& each) {
        const auto ids =
            std::span(each.componentIds).first(each.componentCount);
        return each.serviceId == wanted.serviceId &&
               std::ranges::find(ids, wanted.componentId) != ids.end();
    });
}

/// Adds the tuned FM frequency.
// uses-cert: stamp GOLD CDD6-5655-5E39-6235
void addFm(Listening& now, const FmReceiver& fm) noexcept
{
    now.band = Band::Fm;
    if (const auto signal = fm.signal()) {
        const auto tuned = FmFrequency::make(signal->frequency);
        if (tuned) {
            now.fm = *tuned;
        }
    }
}

/// Adds the tuned DAB channel.
// uses-cert: stamp GOLD DA90-DCCD-BD06-E8DB
void addDab(Listening& now, const DabTuner& dab) noexcept
{
    now.band = Band::Dab;
    if (const auto signal = dab.signal()) {
        const auto tuned =
            DabChannel::fromIndex(signal->lock.tunedIndex.value());
        if (tuned) {
            now.dab = *tuned;
        }
    }
}

}  // namespace

// uses-cert: stamp GOLD 9F54-001C-5588-3D6D
RadioTuners::RadioTuners(const TunerPorts& ports) noexcept
    : ports_(ports)
{
    forget();
}

// uses-cert: stamp GOLD C09B-B170-8A1F-BE41
void RadioTuners::forget() noexcept
{
    fm_.emplace(ports_.transport, ports_.boot, ports_.stc, ports_.clock);
    dab_.emplace(ports_.transport, ports_.boot, ports_.stc,
                 ports_.injection);
    playing_.reset();
}

// uses-cert: stamp GOLD 3808-68C5-8580-74F2
FmReceiver& RadioTuners::fm() noexcept
{
    return *fm_;
}

// uses-cert: stamp GOLD 052E-C137-A85E-ECD0
DabTuner& RadioTuners::dab() noexcept
{
    return *dab_;
}

// uses-cert: stamp GOLD D5CE-6C05-8C55-D369
RadioStatus RadioTuners::tuneDab(DabChannel channel,
                                AntennaCapacitor capacitor)
{
    playing_.reset();
    return dab_->tune(channel, capacitor);
}

// uses-cert: stamp GOLD D9B7-F220-EAB4-3D16
RadioStatus RadioTuners::beginTuneDab(DabChannel channel)
{
    playing_.reset();
    return dab_->beginTune(channel);
}

// uses-cert: stamp GOLD 43CA-F229-7C2A-01BD
RadioStatus RadioTuners::startService(const DabServiceRef& service)
{
    const auto& list = dab_->serviceList();
    if (!list) {
        return std::unexpected(RadioError::NotReady);
    }
    if (!isListed(*list, service)) {
        return std::unexpected(RadioError::UnknownService);
    }
    return stopService()
        .and_then([&] {
            return dab_->sendService(startDigitalService(service));
        })
        .transform([&] { playing_ = service; });
}

// uses-cert: stamp GOLD 9080-0214-2D37-A5B9
RadioStatus RadioTuners::stopService()
{
    if (!playing_) {
        return {};
    }
    return dab_->sendService(stopDigitalService(*playing_))
        .transform([&] { playing_.reset(); });
}

// uses-cert: stamp GOLD 8771-A125-AE8D-A23B
RadioPublications RadioTuners::publications() const noexcept
{
    RadioPublications read{.services = dab_->serviceList()};
    if (ports_.boot.state().isBooted(Band::Fm)) {
        read.programme = fm_->programme();
        read.reception = fm_->reception();
    }
    return read;
}

// uses-cert: stamp GOLD 0F90-B354-1D4A-4E6C
Listening RadioTuners::listening() const noexcept
{
    Listening now;
    if (ports_.boot.state().isBooted(Band::Fm)) {
        addFm(now, *fm_);
    }
    if (ports_.boot.state().isBooted(Band::Dab)) {
        addDab(now, *dab_);
        now.service = playing_;
    }
    return now;
}

// uses-cert: stamp GOLD 92AA-A3AE-29D5-FC8C
void RadioTuners::addReadings(RadioHealth& readings) const noexcept
{
    readings.fm = fm_->signal();
    readings.dab = dab_->signal();
}

}  // namespace radio
