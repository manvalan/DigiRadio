// uses-cert: stamp-file GOLD 2AE1-7856-D5C5-C518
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

// uses-cert: stamp GOLD 3ED0-789B-91AE-9BF1
RadioTuners::RadioTuners(SiTransport& transport,
                         const IBootStatus& boot,
                         StcWaiter& stc,
                         const core::IMonotonicClock& clock) noexcept
    : transport_(transport), boot_(boot), stc_(stc), clock_(clock)
{
    forget();
}

// uses-cert: stamp GOLD C427-EFDF-7373-61F7
void RadioTuners::forget() noexcept
{
    fm_.emplace(transport_, boot_, stc_, clock_);
    dab_.emplace(transport_, boot_, stc_);
    playing_.reset();
}

// uses-cert: stamp GOLD FDE9-C310-CF17-1006
FmReceiver& RadioTuners::fm() noexcept
{
    return *fm_;
}

// uses-cert: stamp GOLD F340-ACC6-DAB4-67EB
DabTuner& RadioTuners::dab() noexcept
{
    return *dab_;
}

// uses-cert: stamp GOLD 9799-468A-3B5D-6481
TunerLink RadioTuners::dabLink() noexcept
{
    return {transport_, boot_, stc_, Band::Dab};
}

// uses-cert: stamp GOLD A380-5D57-0D7D-FC84
RadioStatus RadioTuners::tuneDab(DabChannel channel,
                                AntennaCapacitor capacitor)
{
    playing_.reset();
    return dab_->tune(channel, capacitor);
}

// uses-cert: stamp GOLD 95CA-A453-6C58-D382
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

// uses-cert: stamp GOLD C87F-2FB2-F43C-8B8A
RadioStatus RadioTuners::stopService()
{
    if (!playing_) {
        return {};
    }
    return dab_->stopService(*playing_).transform([&] { playing_.reset(); });
}

// uses-cert: stamp GOLD 4B0B-CD86-E91B-44C8
RadioPublications RadioTuners::publications() const noexcept
{
    RadioPublications read{.services = dab_->serviceList()};
    if (boot_.state().isBooted(Band::Fm)) {
        read.programme = fm_->programme();
        read.reception = fm_->reception();
    }
    return read;
}

// uses-cert: stamp GOLD CAA7-35F3-EB4E-E1E8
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

// uses-cert: stamp GOLD AAB9-6E6F-1512-40AD
void RadioTuners::addReadings(RadioHealth& readings) const noexcept
{
    readings.fm = fm_->signal();
    readings.dab = dab_->signal();
}

}  // namespace radio
