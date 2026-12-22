// uses-cert: stamp-file GOLD 1FE1-43B4-2508-5A47
/// @file
/// The radio desk.

#include "radio/radio_desk.hpp"

#include <cstddef>
#include <cstdint>

#include "radio/crystal_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD A72B-6F5D-DFEC-BEE9
RadioDesk::RadioDesk(RadioHardware& radio, IDelay& delay) noexcept
    : radio_(radio), delay_(delay)
{
}

// uses-cert: stamp GOLD 45C3-D12F-37A8-0BCF
Listening RadioDesk::listening() const noexcept
{
    return radio_.tuners.listening();
}

// uses-cert: stamp GOLD 6E16-5A4F-1565-F6C1
RadioStatus RadioDesk::tune(const FmFrequency& frequency)
{
    return radio_.band.ensure(Band::Fm).and_then(
        [&] { return radio_.tuners.fm().tune(frequency); });
}

// uses-cert: stamp GOLD 9243-318C-8E43-4B6A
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

// uses-cert: stamp GOLD 1851-1319-322E-225B
RadioStatus RadioDesk::restart(Band band)
{
    return radio_.band.shutdown().and_then(
        [&] { return radio_.band.ensure(band); });
}

// uses-cert: stamp GOLD 7C98-CDB6-BEA2-C65E
RestoreOutcome RadioDesk::restore(const Listening& before)
{
    const RadioStatus back = retune(before);
    if (!back) {
        return RestoreOutcome::Failed;
    }
    return before.isTuned() ? RestoreOutcome::Restored
                            : RestoreOutcome::NothingToRestore;
}

// uses-cert: stamp GOLD 7961-38C9-D391-1C77
RadioStatus RadioDesk::retune(const Listening& before)
{
    if (before.band == RadioBand::None) {
        return radio_.band.shutdown();
    }
    if (before.band == RadioBand::Dab) {
        return retuneDab(before);
    }
    return radio_.band.ensure(Band::Fm).and_then([&]() -> RadioStatus {
        return before.fm ? radio_.tuners.fm().tune(*before.fm)
                         : RadioStatus{};
    });
}

// uses-cert: stamp GOLD 873C-D7F5-58A5-D399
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

// uses-cert: stamp GOLD 0FF1-00EC-0684-4E9B
RadioStatus RadioDesk::replay(const DabServiceRef& service)
{
    RadioStatus played = std::unexpected(RadioError::NotReady);
    for (std::size_t tried = 0; tried < kListTries && !played; ++tried) {
        delay_.waitMs(
            static_cast<std::uint32_t>(kListRetryPeriod.value()));
        played = radio_.tuners.dab().loadServiceList().and_then(
            [&] { return radio_.tuners.startService(service); });
    }
    return played;
}

}  // namespace radio
