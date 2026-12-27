// uses-cert: stamp-file GOLD 9395-0038-2B6D-766C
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

// uses-cert: stamp GOLD B3A8-AD2B-FB6D-17C1
RadioTuners::RadioTuners(SiTransport& transport,
                         const IBootStatus& boot,
                         StcWaiter& stc,
                         const core::IMonotonicClock& clock) noexcept
    : transport_(transport), boot_(boot), stc_(stc), clock_(clock)
{
    forget();
}

// uses-cert: stamp GOLD 3B93-9740-3ABA-7F51
void RadioTuners::forget() noexcept
{
    fm_.emplace(transport_, boot_, stc_, clock_);
    dab_.emplace(transport_, boot_, stc_);
    playing_.reset();
}

// uses-cert: stamp GOLD 8425-B2A7-505E-EC19
FmReceiver& RadioTuners::fm() noexcept
{
    return *fm_;
}

// uses-cert: stamp GOLD 4A5E-5EC3-9C34-3176
DabTuner& RadioTuners::dab() noexcept
{
    return *dab_;
}

// uses-cert: stamp GOLD B0CE-EF8F-C157-DB20
RadioStatus RadioTuners::tuneDab(DabChannel channel,
                                AntennaCapacitor capacitor)
{
    playing_.reset();
    return dab_->tune(channel, capacitor);
}

// uses-cert: stamp GOLD 7F0A-9A05-4F36-0FB4
RadioStatus RadioTuners::beginTuneDab(DabChannel channel)
{
    playing_.reset();
    return dab_->beginTune(channel);
}

// uses-cert: stamp GOLD 373E-C351-07C0-D740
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

// uses-cert: stamp GOLD 4C23-1666-5C53-254D
RadioStatus RadioTuners::stopService()
{
    if (!playing_) {
        return {};
    }
    return dab_->sendService(stopDigitalService(*playing_))
        .transform([&] { playing_.reset(); });
}

// uses-cert: stamp GOLD D3DF-E946-59E9-B209
RadioPublications RadioTuners::publications() const noexcept
{
    RadioPublications read{.services = dab_->serviceList()};
    if (boot_.state().isBooted(Band::Fm)) {
        read.programme = fm_->programme();
        read.reception = fm_->reception();
    }
    return read;
}

// uses-cert: stamp GOLD 211C-944A-F518-563D
Listening RadioTuners::listening() const noexcept
{
    Listening now;
    if (boot_.state().isBooted(Band::Fm)) {
        addFm(now, *fm_);
    }
    if (boot_.state().isBooted(Band::Dab)) {
        addDab(now, *dab_);
        now.service = playing_;
    }
    return now;
}

// uses-cert: stamp GOLD BB81-30CF-108F-5503
void RadioTuners::addReadings(RadioHealth& readings) const noexcept
{
    readings.fm = fm_->signal();
    readings.dab = dab_->signal();
}

}  // namespace radio
