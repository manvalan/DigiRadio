// uses-cert: stamp-file GOLD 903F-9308-ABC4-F2F0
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
// uses-cert: stamp GOLD 0252-6E9E-E9D0-67D0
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
// uses-cert: stamp GOLD 4D35-ADA8-FC78-8057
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
// uses-cert: stamp GOLD 80B0-8420-187A-26AD
class BtScanDuration {
public:
    /// The duration, or OutOfRange.
    [[nodiscard]] static std::expected<BtScanDuration, ApiError> make(
        core::Delay<core::s> duration);

    /// The duration of a request that states none.
    // uses-cert: stamp GOLD 1309-E60E-88D7-C219
    [[nodiscard]] static BtScanDuration standard() noexcept
    {
        return BtScanDuration(core::Delay<core::s>(kDefaultBtScanSeconds));
    }

    /// The seconds it listens.
    // uses-cert: stamp GOLD DD10-04C1-D701-B7F0
    [[nodiscard]] core::Delay<core::s> value() const noexcept
    {
        return value_;
    }

private:
    // uses-cert: stamp GOLD DF9C-BFAE-30C1-44D7
    explicit BtScanDuration(core::Delay<core::s> value) noexcept
        : value_(value)
    {
    }

    core::Delay<core::s> value_;
};

/// Name of another device: at most kMaxPeerNameBytes bytes and no control
/// character; it may be empty, as many devices tell none.
// uses-cert: stamp GOLD B162-329C-6EEE-06DC
class BtPeerName {
public:
    /// The name, or OutOfRange.
    [[nodiscard]] static std::expected<BtPeerName, ApiError> make(
        std::string_view text);

    /// Its text.
    // uses-cert: stamp GOLD 5F2E-C643-06D7-B6AB
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

private:
    // uses-cert: stamp GOLD 45DF-B6D4-4770-4710
    explicit BtPeerName(std::string text) : text_(std::move(text)) {}

    std::string text_;
};

/// Family of the positions of a device in a list of the module.
// uses-cert: stamp GOLD DA81-8282-4329-3EF9
struct BtDeviceIndexTag {
    /// Width of a position.
    using Rep = std::uint8_t;
};

/// Position of a device in a list of the module.
using BtDeviceIndex = core::Id<BtDeviceIndexTag>;

/// The module as last seen; no value of it needs a command to be read.
// uses-cert: stamp GOLD 9B75-AB69-E371-CBE8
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
// uses-cert: stamp GOLD 52EB-89B0-CD73-4636
struct BtDeviceView {
    /// Position in the list.
    BtDeviceIndex index;
    /// Its address.
    core::MacAddress mac;
    /// Its name.
    BtPeerName name;
};

/// A device a scan found.
// uses-cert: stamp GOLD 48D7-3FE4-36FB-C5A5
struct BtScanHit {
    /// The device.
    BtDeviceView device;
    /// Its signal.
    core::Level<core::dBm> rssi;
};

/// The speaker to connect.
// uses-cert: stamp GOLD 7720-4CD7-29D7-9A41
struct BtConnectRequest {
    /// Its address.
    core::MacAddress mac;
    /// Its name, possibly empty.
    BtPeerName name;
    /// Whether it replaces the saved one.
    SpeakerMemory memory;
};

/// The speaker kept for the reconnection.
// uses-cert: stamp GOLD 172D-BD62-7F8F-46BE
struct BtSpeaker {
    /// Its address.
    core::MacAddress mac;
    /// Its name.
    BtPeerName name;
};

}  // namespace api
