// uses-cert: stamp-file GOLD B44B-D0C6-D414-B437
/// @file
/// Receiver of the link events of the Wi-Fi station.
#pragma once

namespace boot_shell {

/// Told when the station gets or loses its network address. The events come
/// from the Wi-Fi driver, so the listener must not block in them.
// uses-cert: stamp GOLD B0F7-0081-4FA8-EC04
class IWifiLinkListener {
public:
    /// Lets the concrete listener release its resources.
    virtual ~IWifiLinkListener() = default;

    /// The station has obtained an address on the network.
    virtual void onLinkUp() = 0;

    /// The station has lost the network, or a join attempt has failed.
    virtual void onLinkDown() = 0;
};

}  // namespace boot_shell
