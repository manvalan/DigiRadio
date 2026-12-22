// uses-cert: stamp-file GOLD EF26-E4B6-BEAB-9786
/// @file
/// Name and values of the "wifi_origin" member of the health card.
#pragma once

namespace boot {

/// Name of the member.
constexpr char kWifiOriginSectionName[] = "wifi_origin";

/// The station uses the production credentials.
constexpr char kWifiOriginProduction[] = "prod";

/// The station uses the credentials of the safe image.
constexpr char kWifiOriginSafe[] = "safe";

}  // namespace boot
