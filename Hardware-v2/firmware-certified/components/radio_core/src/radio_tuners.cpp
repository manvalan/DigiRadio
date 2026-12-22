// uses-cert: stamp-file GOLD 838E-EA19-EE91-1774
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

}  // namespace

// uses-cert: stamp GOLD 3CCD-AA6E-D584-89A8
RadioTuners::RadioTuners(SiTransport& transport,
                         const IBootStatus& boot,
                         StcWaiter& stc,
                         const core::IMonotonicClock& clock) noexcept
    : transport_(transport), boot_(boot), stc_(stc), clock_(clock)
{
    forget();
}

// uses-cert: stamp GOLD F9CE-110E-16F4-BFE3
void RadioTuners::forget() noexcept
{
    fm_.emplace(transport_, boot_, stc_, clock_);
    dab_.emplace(transport_, boot_, stc_);
    playing_.reset();
}

// uses-cert: stamp GOLD 4095-AD33-553D-CD89
FmReceiver& RadioTuners::fm() noexcept
{
    return *fm_;
}

// uses-cert: stamp GOLD 1120-C699-5943-4A4D
DabTuner& RadioTuners::dab() noexcept
{
    return *dab_;
}

// uses-cert: stamp GOLD 9CD1-C2BF-F3A3-B22A
RadioStatus RadioTuners::tuneDab(DabChannel channel,
                                AntennaCapacitor capacitor)
{
    playing_.reset();
    return dab_->tune(channel, capacitor);
}

// uses-cert: stamp GOLD F651-E4F8-672B-6D07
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
        .and_then([&] { return dab_->startService(service); })
        .transform([&] { playing_ = service; });
}

// uses-cert: stamp GOLD 0F52-8D15-047E-28E3
RadioStatus RadioTuners::stopService()
{
    if (!playing_) {
        return {};
    }
    return dab_->stopService(*playing_).transform([&] { playing_.reset(); });
}

// uses-cert: stamp GOLD 254A-0AE9-E84D-8CDE
std::optional<ServiceList> RadioTuners::services() const noexcept
{
    return dab_->serviceList();
}

// uses-cert: stamp GOLD 4FB9-816D-7B52-8F4D
Listening RadioTuners::listening() const noexcept
{
    Listening now;
    if (boot_.state().isBooted(Band::Fm)) {
        addFm(now);
    }
    if (boot_.state().isBooted(Band::Dab)) {
        addDab(now);
    }
    return now;
}

// uses-cert: stamp GOLD 032F-7168-3BA5-A6FE
void RadioTuners::addFm(Listening& now) const noexcept
{
    now.band = Band::Fm;
    if (const auto signal = fm_->signal()) {
        const auto tuned = FmFrequency::make(signal->frequency);
        if (tuned) {
            now.fm = *tuned;
        }
    }
}

// uses-cert: stamp GOLD 9E68-8721-1A84-DAF1
void RadioTuners::addDab(Listening& now) const noexcept
{
    now.band = Band::Dab;
    now.service = playing_;
    if (const auto signal = dab_->signal()) {
        const auto tuned =
            DabChannel::fromIndex(signal->lock.tunedIndex.value());
        if (tuned) {
            now.dab = *tuned;
        }
    }
}

// uses-cert: stamp GOLD 673E-7AEB-7227-C813
void RadioTuners::addReadings(RadioHealth& readings) const noexcept
{
    readings.fm = fm_->signal();
    readings.dab = dab_->signal();
}

}  // namespace radio
