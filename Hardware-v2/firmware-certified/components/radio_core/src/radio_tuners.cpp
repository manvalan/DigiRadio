// uses-cert: stamp-file GOLD C360-9A65-4B3D-86D4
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

// uses-cert: stamp GOLD EF05-18C2-4C91-EDA3
RadioTuners::RadioTuners(SiTransport& transport,
                         const IBootStatus& boot,
                         StcWaiter& stc) noexcept
    : transport_(transport), boot_(boot), stc_(stc)
{
    forget();
}

// uses-cert: stamp GOLD 87A2-4332-3397-D31E
void RadioTuners::forget() noexcept
{
    fm_.emplace(transport_, boot_, stc_);
    dab_.emplace(transport_, boot_, stc_);
    playing_.reset();
}

// uses-cert: stamp GOLD 1357-42AE-7236-EE0A
FmTuner& RadioTuners::fm() noexcept
{
    return *fm_;
}

// uses-cert: stamp GOLD A726-B832-C6BE-58D0
DabTuner& RadioTuners::dab() noexcept
{
    return *dab_;
}

// uses-cert: stamp GOLD B142-9DE1-D280-DC45
RadioStatus RadioTuners::tuneDab(DabChannel channel)
{
    playing_.reset();
    return dab_->tune(channel);
}

// uses-cert: stamp GOLD 5974-BC22-A450-2C15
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

// uses-cert: stamp GOLD B08B-54C4-520B-1B9B
RadioStatus RadioTuners::stopService()
{
    if (!playing_) {
        return {};
    }
    return dab_->stopService(*playing_).transform([&] { playing_.reset(); });
}

// uses-cert: stamp GOLD 5136-E42D-7A48-1EF2
std::optional<ServiceList> RadioTuners::services() const noexcept
{
    return dab_->serviceList();
}

// uses-cert: stamp GOLD 4AF4-3ADF-79BD-6866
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

// uses-cert: stamp GOLD 602C-093C-65D4-1CA9
void RadioTuners::addFm(Listening& now) const noexcept
{
    now.band = RadioBand::Fm;
    if (const auto signal = fm_->signal()) {
        const auto tuned = FmFrequency::fromKHz(signal->frequencyKhz);
        if (tuned) {
            now.fm = *tuned;
        }
    }
}

// uses-cert: stamp GOLD 4E89-3E5F-BB2F-BC6B
void RadioTuners::addDab(Listening& now) const noexcept
{
    now.band = RadioBand::Dab;
    now.service = playing_;
    if (const auto signal = dab_->signal()) {
        const auto tuned = DabChannel::fromIndex(signal->lock.tunedIndex);
        if (tuned) {
            now.dab = *tuned;
        }
    }
}

// uses-cert: stamp GOLD F3FE-6BAE-FE3F-B960
void RadioTuners::addReadings(RadioHealth& readings) const noexcept
{
    readings.fm = fm_->signal();
    readings.dab = dab_->signal();
}

}  // namespace radio
