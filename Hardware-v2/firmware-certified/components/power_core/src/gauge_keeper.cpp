// uses-cert: stamp-file GOLD 69FF-0755-9F76-6BD1
/// @file
/// Keeps the MAX17048 configured for this board and its alert line free.

#include "power/gauge_keeper.hpp"

#include "power/gauge_constants.hpp"

namespace power {

// uses-cert: stamp GOLD E283-1A96-04BB-D2F6
platform::PlatformResult<GaugeReading> GaugeKeeper::read()
{
    return gauge_.read();
}

// uses-cert: stamp GOLD 14A8-87AF-6231-F227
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

// uses-cert: stamp GOLD A0F2-F2BA-CD6F-9F61
void GaugeKeeper::forget() noexcept
{
    setup_ = GaugeSetup::Unknown;
    last_ = GaugeService{};
}

// uses-cert: stamp GOLD EC41-371D-412B-3EED
const GaugeService& GaugeKeeper::last() const noexcept
{
    return last_;
}

// uses-cert: stamp GOLD EEF1-5937-E1C0-3508
void GaugeKeeper::keepSetup(const GaugeFlags& found)
{
    if (!rested()) {
        rounds_ = Rounds{rounds_.value() + 1};
    }
    if (needsSetup(found)) {
        if (setup_ != GaugeSetup::Failed || rested()) {
            configureNow();
        }
        return;
    }
    if (found.pending() && rested()) {
        // A clear that fails leaves the flags set: a later round sees them
        // again and tries once more.
        rounds_ = Rounds{0};
        static_cast<void>(gauge_.clearAlerts(found));
    }
}

// uses-cert: stamp GOLD 791D-93D0-82C6-D1A4
bool GaugeKeeper::rested() const noexcept
{
    return rounds_.value() >= kGaugeRestRounds;
}

// uses-cert: stamp GOLD 7250-9B1A-6C7D-468A
void GaugeKeeper::configureNow()
{
    rounds_ = Rounds{0};
    setup_ = gauge_.configure().has_value() ? GaugeSetup::Configured
                                            : GaugeSetup::Failed;
}

// uses-cert: stamp GOLD 3195-AD1A-7A18-632F
bool GaugeKeeper::needsSetup(const GaugeFlags& found) const noexcept
{
    const bool configLost =
        (found.config().value() & kConfigCheckedMask.value()) !=
        (kBoardConfigWord.value() & kConfigCheckedMask.value());
    return setup_ != GaugeSetup::Configured || found.resetIndicated() ||
        configLost;
}

// uses-cert: stamp GOLD E572-7BC5-00B3-2F14
std::optional<ChargeRate> GaugeKeeper::rateNow()
{
    const auto rate = gauge_.rate();
    if (!rate.has_value()) {
        return std::nullopt;
    }
    return *rate;
}

}  // namespace power
