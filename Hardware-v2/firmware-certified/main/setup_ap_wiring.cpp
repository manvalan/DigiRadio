// uses-cert: stamp-file GOLD 3195-0C1C-F994-D1BB
/// @file
/// Construction of the setup access point on the Wi-Fi task.
#include "wiring.hpp"

#include <array>
#include <cstdint>

#include "esp_mac.h"

namespace firmware {

namespace {

/// The Bluetooth address, whose end is in the name printed on the label and
/// in the BLE maintenance name. One that cannot be read stays at zero.
// uses-cert: stamp GOLD 234A-D075-FC93-EC6E
core::MacAddress bluetoothMac()
{
    std::array<std::uint8_t, core::MacAddressTag::kLength> raw{};
    static_cast<void>(esp_read_mac(raw.data(), ESP_MAC_BT));
    return core::MacAddress{raw};
}

}  // namespace

/// The controller publishes in the cell the pages and the health read.
// uses-cert: stamp GOLD 90E0-3CEB-D517-7BB7
SetupApSide::SetupApSide(const WifiWorkParts& parts)
    : accessPoint(parts.link.station, api),
      config(parts.maintenance.stores.password.apSecret, bluetoothMac()),
      controller(setup_ap::ControllerParts{
          {parts.link.station, parts.maintenance.start.wifiPresence,
           parts.roaming.guard.busy},
          accessPoint, config, parts.maintenance.start.apState,
          setup_ap::kDefaultApTiming})
{
}

// uses-cert: stamp GOLD 05A3-09F4-DFFB-C9E5
SafeCopySide::SafeCopySide(const WifiWorkParts& parts)
    : mirror(parts.nvs, writer),
      job(boot::MirrorJobParts{
          parts.link.station, parts.link.station.joined(), link,
          {parts.persistence.credentials, mirror,
           parts.maintenance.stores.production.newer,
           parts.maintenance.stores.production.store},
          parts.roaming.guard.busy,
          parts.maintenance.start.safeCopy.cell})
{
}

/// The access point comes after the station has had its turn.
// uses-cert: stamp GOLD 02D4-4C4C-0DC9-8745
WifiWork::WifiWork(const WifiWorkParts& parts)
    : joining(parts.maintenance.rejoin, parts.roaming.loop),
      safeCopy(parts),
      saved(parts, safeCopy.link),
      setup(parts)
{
}

}  // namespace firmware
