// uses-cert: stamp-file GOLD 7A80-354A-B5FE-BDC9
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
// uses-cert: stamp GOLD 3A0F-1776-F69F-E859
core::MacAddress bluetoothMac()
{
    std::array<std::uint8_t, core::MacAddressTag::kLength> raw{};
    static_cast<void>(esp_read_mac(raw.data(), ESP_MAC_BT));
    return core::MacAddress{raw};
}

}  // namespace

/// The controller publishes in the cell the pages and the health read.
// uses-cert: stamp GOLD 1ACC-7212-0FC8-4394
SetupApSide::SetupApSide(const WifiWorkParts& parts)
    : accessPoint(parts.link.station, api),
      config(parts.maintenance.stores.password.apSecret, bluetoothMac()),
      controller(setup_ap::ControllerParts{
          {parts.link.station, parts.maintenance.start.wifiPresence,
           parts.roaming.update},
          accessPoint, config, parts.maintenance.start.apState,
          setup_ap::kDefaultApTiming})
{
}

// uses-cert: stamp GOLD 5F68-4A86-7A3E-06E7
SafeCopySide::SafeCopySide(const WifiWorkParts& parts)
    : mirror(parts.nvs, writer),
      job(boot::MirrorJobParts{
          parts.link.station, parts.link.station.joined(), link,
          parts.persistence.credentials, mirror, parts.roaming.update,
          parts.maintenance.start.safeCopy.cell})
{
}

/// The access point comes after the station has had its turn.
// uses-cert: stamp GOLD 2013-5AFA-344A-5A1C
WifiWork::WifiWork(const WifiWorkParts& parts)
    : joining(parts.maintenance.rejoin, parts.roaming.loop),
      safeCopy(parts),
      setup(parts)
{
}

}  // namespace firmware
