// uses-cert: stamp-file GOLD 0A94-C360-EE13-9544
/// @file
/// Keeps the MAX17048 configured for this board and its alert line free.

#include "power/gauge_keeper.hpp"

#include "power/gauge_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 64D9-A8DC-C252-6C6C
platform::PlatformResult<GaugeReading> GaugeKeeper::read()
{
    return gauge_.read();
}

// uses-cert: stamp GOLD 3597-7E19-759A-7525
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

// uses-cert: stamp GOLD DD7D-98C8-EB70-1E40
void GaugeKeeper::forget() noexcept
{
    setup_ = GaugeSetup::Unknown;
    last_ = GaugeService{};
}

// uses-cert: stamp GOLD BA43-877C-541D-A658
const GaugeService& GaugeKeeper::last() const noexcept
{
    return last_;
}

// uses-cert: stamp GOLD 8A23-0414-FB15-572C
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

// uses-cert: stamp GOLD EF75-3F12-41EF-9A32
bool GaugeKeeper::rested() const noexcept
{
    return rounds_.value() >= kGaugeRestRounds;
}

// uses-cert: stamp GOLD 14E8-A302-4D97-E462
void GaugeKeeper::configureNow()
{
    rounds_ = Rounds{0};
    setup_ = gauge_.configure().has_value() ? GaugeSetup::Configured
                                            : GaugeSetup::Failed;
}

// uses-cert: stamp GOLD B6FD-D04E-5C6C-BEFA
bool GaugeKeeper::needsSetup(const GaugeFlags& found) const noexcept
{
    const bool configLost =
        (found.config().value() & kConfigCheckedMask.value()) !=
        (kBoardConfigWord.value() & kConfigCheckedMask.value());
    return setup_ != GaugeSetup::Configured || found.resetIndicated() ||
        configLost;
}

// uses-cert: stamp GOLD 2602-52ED-9D14-33DA
std::optional<ChargeRate> GaugeKeeper::rateNow()
{
    const auto rate = gauge_.rate();
    if (!rate.has_value()) {
        return std::nullopt;
    }
    return *rate;
}

}  // namespace power
