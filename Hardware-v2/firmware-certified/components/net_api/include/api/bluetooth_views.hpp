// uses-cert: stamp-file GOLD E668-6567-21E1-B68E
/// @file
/// The values of the Bluetooth ports, as the app sees the module.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "api/api_error.hpp"
#include "api/bluetooth_constants.hpp"
#include "boot/bt_status.hpp"
#include "bt1058/a2dp_tracker.hpp"
#include "bt1058/bt_device_name.hpp"
#include "core/bounded.hpp"
#include "core/id.hpp"
#include "core/ids.hpp"
#include "core/quantity.hpp"

namespace api {

/// Whether the module is visible for pairing.
enum class PairingState : std::uint8_t { Closed, Open };

/// The A2DP codec of the connection, as negotiated.
enum class A2dpCodec : std::uint8_t {
    Unknown,
    Sbc,
    Aptx,
    AptxHd,
    AptxLl,
    AptxAdaptive
};

/// Reconnection attempts the module takes; 0 switches them off.
// uses-cert: stamp GOLD E248-F466-F4FC-EB68
struct ReconnectAttemptsRange {
    /// No automatic reconnection.
    static constexpr std::uint8_t kMin = 0;
    /// The most the module takes.
    static constexpr std::uint8_t kMax = kMaxReconnectAttempts;
};

/// Attempts of the automatic reconnection.
using ReconnectAttempts =
    core::Bounded<std::uint8_t, ReconnectAttemptsRange>;

/// Which codecs may be negotiated, one bit each; SBC always may.
// uses-cert: stamp GOLD 65A5-93BF-EFE0-B5B5
struct CodecMaskRange {
    /// SBC only.
    static constexpr std::uint8_t kMin = 0;
    /// Every codec of the module.
    static constexpr std::uint8_t kMax = kMaxCodecMask;
};

/// The codecs admitted.
using A2dpCodecMask = core::Bounded<std::uint8_t, CodecMaskRange>;

/// What the module is doing for the app.
enum class BtJobView : std::uint8_t { None, Scan, Connect };

/// Whether the module confirmed, by reading its list back, that the pairing
/// is gone.
enum class BtUnpairing : std::uint8_t { NotConfirmed, Confirmed };

/// Whether to open or close the pairing window.
enum class PairingRequest : std::uint8_t { Start, Stop };

/// Whether to switch the module on or off; never the analog section.
enum class BtPower : std::uint8_t { On, Off };

/// Whether a connected speaker replaces the saved one.
enum class SpeakerMemory : std::uint8_t { Forget, Keep };

/// How long a scan listens: 1 to 255 seconds.
// uses-cert: stamp GOLD 7975-DF26-250B-0A69
class BtScanDuration {
public:
    /// The duration, or OutOfRange.
    [[nodiscard]] static std::expected<BtScanDuration, ApiError> make(
        core::Delay<core::s> duration);

    /// The duration of a request that states none.
    // uses-cert: stamp GOLD 22C9-949A-008B-AC8E
    [[nodiscard]] static BtScanDuration standard() noexcept
    {
        return BtScanDuration(core::Delay<core::s>(kDefaultBtScanSeconds));
    }

    /// The seconds it listens.
    // uses-cert: stamp GOLD B760-177F-A883-65E2
    [[nodiscard]] core::Delay<core::s> value() const noexcept
    {
        return value_;
    }

private:
    // uses-cert: stamp GOLD B13F-BB84-7BF7-F1F6
    explicit BtScanDuration(core::Delay<core::s> value) noexcept
        : value_(value)
    {
    }

    core::Delay<core::s> value_;
};

/// Name of another device: at most kMaxPeerNameBytes bytes and no control
/// character; it may be empty, as many devices tell none.
// uses-cert: stamp GOLD 6FA9-FE29-CB1F-1FAC
class BtPeerName {
public:
    /// The name, or OutOfRange.
    [[nodiscard]] static std::expected<BtPeerName, ApiError> make(
        std::string_view text);

    /// Its text.
    // uses-cert: stamp GOLD 8F1E-E0D3-BF1B-3ACD
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

private:
    // uses-cert: stamp GOLD 4482-0397-9E80-AD4C
    explicit BtPeerName(std::string text) : text_(std::move(text)) {}

    std::string text_;
};

/// Family of the positions of a device in a list of the module.
// uses-cert: stamp GOLD 418B-1505-AEA1-EE21
struct BtDeviceIndexTag {
    /// Width of a position.
    using Rep = std::uint8_t;
};

/// Position of a device in a list of the module.
using BtDeviceIndex = core::Id<BtDeviceIndexTag>;

/// The module as last seen; no value of it needs a command to be read.
// uses-cert: stamp GOLD C29C-F314-C85B-7997
struct BtStatusView {
    /// Where the module is; only Ready counts as booted.
    boot::BtStatus module = boot::BtStatus::NotStarted;
    /// The pairing window.
    PairingState pairing = PairingState::Closed;
    /// The A2DP state.
    bt1058::A2dpState a2dp = bt1058::A2dpState::Unknown;
    /// The name the module shows, when known.
    std::optional<bt1058::BtDeviceName> deviceName;
    /// Attempts of the automatic reconnection.
    ReconnectAttempts autoReconnect = ReconnectAttempts::fixed(0);
    /// The long operation under way.
    BtJobView job = BtJobView::None;
};

/// A device of a list of the module.
// uses-cert: stamp GOLD D33C-9485-8897-C687
struct BtDeviceView {
    /// Position in the list.
    BtDeviceIndex index;
    /// Its address.
    core::MacAddress mac;
    /// Its name.
    BtPeerName name;
};

/// A device a scan found.
// uses-cert: stamp GOLD 1DD8-880A-C7CA-C0E7
struct BtScanHit {
    /// The device.
    BtDeviceView device;
    /// Its signal.
    core::Level<core::dBm> rssi;
};

/// The speaker to connect.
// uses-cert: stamp GOLD F24D-C82B-C3CE-EAFF
struct BtConnectRequest {
    /// Its address.
    core::MacAddress mac;
    /// Its name, possibly empty.
    BtPeerName name;
    /// Whether it replaces the saved one.
    SpeakerMemory memory;
};

/// The speaker kept for the reconnection.
// uses-cert: stamp GOLD 55B1-513A-FF3B-7C43
struct BtSpeaker {
    /// Its address.
    core::MacAddress mac;
    /// Its name.
    BtPeerName name;
};

}  // namespace api
