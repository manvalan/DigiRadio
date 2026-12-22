// uses-cert: stamp-file GOLD D989-4DAD-4BB6-9D73
/// @file
/// Values of the network time.
#pragma once

namespace svc_shell {

/// The time server. PLACEHOLDER: the reserved name below never resolves,
/// so the clock stays not synchronized. The owner of the product has to give
/// the real name: the NTP Pool forbids its generic names in a device and
/// asks for a vendor zone.
inline constexpr char kNtpServer[] = "vendor-zone.invalid";

}  // namespace svc_shell
