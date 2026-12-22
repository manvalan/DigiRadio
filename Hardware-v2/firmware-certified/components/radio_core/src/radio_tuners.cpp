// uses-cert: stamp-file GOLD 79F4-372A-85E6-69DA
/// @file
/// The tuners of the service.

#include "radio/radio_tuners.hpp"

#include <algorithm>
#include <span>

namespace radio {

namespace {

/// Whether the list has that component of that service.
// uses-cert: stamp GOLD EE3F-56F3-5C36-1220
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
// uses-cert: stamp GOLD 8123-E9B1-A1C0-59B8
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
// uses-cert: stamp GOLD C89A-1241-470C-8EF6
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

// uses-cert: stamp GOLD 2945-5240-AA8E-BBA4
RadioTuners::RadioTuners(SiTransport& transport,
                         const IBootStatus& boot,
                         StcWaiter& stc,
                         const core::IMonotonicClock& clock) noexcept
    : transport_(transport), boot_(boot), stc_(stc), clock_(clock)
{
    forget();
}

// uses-cert: stamp GOLD 3A81-283C-40A6-E4C7
void RadioTuners::forget() noexcept
{
    fm_.emplace(transport_, boot_, stc_, clock_);
    dab_.emplace(transport_, boot_, stc_);
    playing_.reset();
}

// uses-cert: stamp GOLD 8B9C-B54E-D25F-0C67
FmReceiver& RadioTuners::fm() noexcept
{
    return *fm_;
}

// uses-cert: stamp GOLD 723F-BF43-79F3-4AC4
DabTuner& RadioTuners::dab() noexcept
{
    return *dab_;
}

// uses-cert: stamp GOLD 45A6-3D96-CBB0-25EE
RadioStatus RadioTuners::tuneDab(DabChannel channel,
                                AntennaCapacitor capacitor)
{
    playing_.reset();
    return dab_->tune(channel, capacitor);
}

// uses-cert: stamp GOLD 84FF-BFCD-46DA-2E08
RadioStatus RadioTuners::beginTuneDab(DabChannel channel)
{
    playing_.reset();
    return dab_->beginTune(channel);
}

// uses-cert: stamp GOLD 29CB-1AA3-9CB3-BF32
RadioStatus RadioTuners::startService(const DabServiceRef& service)
{
    const auto list = dab_->serviceList();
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

// uses-cert: stamp GOLD 357C-5F5F-CF5A-8300
RadioStatus RadioTuners::stopService()
{
    if (!playing_) {
        return {};
    }
    return dab_->sendService(stopDigitalService(*playing_))
        .transform([&] { playing_.reset(); });
}

// uses-cert: stamp GOLD C105-B876-07B7-2BA0
RadioPublications RadioTuners::publications() const noexcept
{
    RadioPublications read{.services = dab_->serviceList()};
    if (boot_.state().isBooted(Band::Fm)) {
        read.programme = fm_->programme();
        read.reception = fm_->reception();
    }
    return read;
}

// uses-cert: stamp GOLD F9A5-69C7-2FCF-69EC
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

// uses-cert: stamp GOLD 702C-448B-A62E-C5F4
void RadioTuners::addReadings(RadioHealth& readings) const noexcept
{
    readings.fm = fm_->signal();
    readings.dab = dab_->signal();
}

}  // namespace radio
