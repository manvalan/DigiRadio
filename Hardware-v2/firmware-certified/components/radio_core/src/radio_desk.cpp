// uses-cert: stamp-file GOLD 1260-96E1-BB1E-D126
/// @file
/// The radio desk.

#include "radio/radio_desk.hpp"

#include <cstddef>
#include <cstdint>

#include "radio/crystal_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 7604-A3F7-A29D-5204
RadioDesk::RadioDesk(RadioHardware& radio, IDelay& delay) noexcept
    : radio_(radio), delay_(delay)
{
}

// uses-cert: stamp GOLD A7E7-F96C-4420-4EBC
Listening RadioDesk::listening() const noexcept
{
    return radio_.tuners.listening();
}

// uses-cert: stamp GOLD CB88-D922-5302-6DB3
RadioStatus RadioDesk::tune(const FmFrequency& frequency)
{
    return radio_.band.ensure(Band::Fm).and_then(
        [&] { return radio_.tuners.fm().tune(frequency); });
}

// uses-cert: stamp GOLD 28B7-6F82-53EF-BE32
RadioResult<FmSignal> RadioDesk::measure()
{
    const RadioStatus measured = radio_.tuners.fm().refresh();
    const auto signal = radio_.tuners.fm().signal();
    if (!measured) {
        return std::unexpected(measured.error());
    }
    if (!signal) {
        return std::unexpected(RadioError::NotReady);
    }
    return *signal;
}

// uses-cert: stamp GOLD B147-723D-B3E5-39BE
RadioStatus RadioDesk::restart(Band band)
{
    return radio_.band.shutdown().and_then(
        [&] { return radio_.band.ensure(band); });
}

// uses-cert: stamp GOLD 537E-40C4-9935-8490
RestoreOutcome RadioDesk::restore(const Listening& before)
{
    const RadioStatus back = retune(before);
    if (!back) {
        return RestoreOutcome::Failed;
    }
    return before.isTuned() ? RestoreOutcome::Restored
                            : RestoreOutcome::NothingToRestore;
}

// uses-cert: stamp GOLD 2BAC-155C-B3F9-E9D9
RadioStatus RadioDesk::retune(const Listening& before)
{
    if (!before.band) {
        return radio_.band.shutdown();
    }
    if (before.band == Band::Dab) {
        return retuneDab(before);
    }
    return radio_.band.ensure(Band::Fm).and_then([&]() -> RadioStatus {
        return before.fm ? radio_.tuners.fm().tune(*before.fm)
                         : RadioStatus{};
    });
}

// uses-cert: stamp GOLD 7F61-1A0B-45BA-8BCC
RadioStatus RadioDesk::retuneDab(const Listening& before)
{
    if (!before.dab) {
        return radio_.band.ensure(Band::Dab);
    }
    return radio_.band.ensureDabPlan()
        .and_then([&] { return radio_.tuners.tuneDab(*before.dab); })
        .and_then([&]() -> RadioStatus {
            return before.service ? replay(*before.service) : RadioStatus{};
        });
}

// uses-cert: stamp GOLD 2C2B-C0D4-2E01-5524
RadioStatus RadioDesk::replay(const DabServiceRef& service)
{
    RadioStatus played = std::unexpected(RadioError::NotReady);
    for (std::size_t tried = 0; tried < kListTries && !played; ++tried) {
        delay_.wait(kListRetryPeriod);
        played = radio_.tuners.dab().loadServiceList().and_then(
            [&] { return radio_.tuners.startService(service); });
    }
    return played;
}

}  // namespace radio
