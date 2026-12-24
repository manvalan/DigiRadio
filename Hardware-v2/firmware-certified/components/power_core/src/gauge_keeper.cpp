// uses-cert: stamp-file GOLD 96DF-33B7-11D0-EDF1
/// @file
/// Keeps the MAX17048 configured for this board and its alert line free.

#include "power/gauge_keeper.hpp"

#include "power/gauge_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 63DE-FD32-EAE0-3679
platform::PlatformResult<GaugeReading> GaugeKeeper::read()
{
    return gauge_.read();
}

// uses-cert: stamp GOLD F8B6-50EE-636F-ED91
void GaugeKeeper::service()
{
    const auto found = gauge_.flags();
    std::optional<GaugeFlags> flags;
    if (found.has_value()) {
        flags = *found;
        keepSetup(*found);
    }
    last_ = GaugeService{.setup = setup_, .flags = flags, .rate = rateNow()};
}

// uses-cert: stamp GOLD 4F6C-92D6-D056-0A30
void GaugeKeeper::forget() noexcept
{
    setup_ = GaugeSetup::Unknown;
    last_ = GaugeService{};
}

// uses-cert: stamp GOLD 130F-1C46-BC39-0601
const GaugeService& GaugeKeeper::last() const noexcept
{
    return last_;
}

// uses-cert: stamp GOLD 9C28-2032-B495-5BEC
void GaugeKeeper::keepSetup(const GaugeFlags& found)
{
    if (needsSetup(found)) {
        setup_ = gauge_.configure().has_value() ? GaugeSetup::Configured
                                                : GaugeSetup::Failed;
        return;
    }
    if (found.pending()) {
        // A clear that fails leaves the flags set: the next round sees them
        // again and tries once more.
        static_cast<void>(gauge_.clearAlerts(found));
    }
}

// uses-cert: stamp GOLD C061-2C03-9894-7733
bool GaugeKeeper::needsSetup(const GaugeFlags& found) const noexcept
{
    const bool configLost =
        (found.config().value() & kConfigCheckedMask.value()) !=
        (kBoardConfigWord.value() & kConfigCheckedMask.value());
    return setup_ != GaugeSetup::Configured || found.resetIndicated() ||
        configLost;
}

// uses-cert: stamp GOLD 1E3A-8CA7-E941-C7AF
std::optional<ChargeRate> GaugeKeeper::rateNow()
{
    const auto rate = gauge_.rate();
    if (!rate.has_value()) {
        return std::nullopt;
    }
    return *rate;
}

}  // namespace power
