// uses-cert: stamp-file GOLD 8744-0AFA-1961-C97B
/// @file
/// The sleep the Wi-Fi station should hold on the supply of the board.

#include "boot/station_power_save.hpp"

namespace boot {

// uses-cert: stamp GOLD 984D-B3AF-3550-8406
StationPowerSave wantedPowerSave(std::optional<SupplyKind> supply) noexcept
{
    if (supply == SupplyKind::External) {
        return StationPowerSave::None;
    }
    return StationPowerSave::MinModem;
}

// uses-cert: stamp GOLD 7FA3-741A-B2CC-17A3
StationPowerSave startPowerSave() noexcept
{
    return wantedPowerSave(std::nullopt);
}

// uses-cert: stamp GOLD 47BD-5E88-FC52-2FA7
PowerSaveFollower::PowerSaveFollower(IStationPowerSave& station) noexcept
    : station_{station}
{
}

// uses-cert: stamp GOLD 1710-FE89-4AF7-8A7B
void PowerSaveFollower::follow(std::optional<SupplyKind> supply)
{
    const StationPowerSave wanted = wantedPowerSave(supply);
    if (taken_ == wanted) {
        return;
    }
    if (station_.apply(wanted)) {
        taken_ = wanted;
    }
}

}  // namespace boot
