// uses-cert: stamp-file GOLD 9457-03D4-1F30-A1FC
/// @file
/// The speakers of the BT1058: addresses, what a search finds, the orders
/// given to the module and how they end.
#pragma once

#include <cstdint>
#include <expected>
#include <string>
#include <variant>
#include <vector>

#include "core/ids.hpp"
#include "core/quantity.hpp"

namespace bt1058 {

/// Address of a speaker.
using BtMac = core::MacAddress;

/// Signal of a speaker.
using BtRssi = core::Level<core::dBm>;

/// One speaker a search heard.
// uses-cert: stamp GOLD A52B-ADB7-C3B8-CEDE
struct BtScanEntry {
    /// Its address.
    BtMac mac;
    /// Its signal.
    BtRssi rssi;
    /// Its name as the module told it, possibly empty.
    std::string name;
};

/// What a search found, without two entries of one address.
using BtScanList = std::vector<BtScanEntry>;

/// Search the speakers around.
// uses-cert: stamp GOLD 6CE3-9BFE-F679-5770
struct BtScanOrder {
    /// How long the module listens.
    core::Delay<core::s> inquiry;
};

/// Connect a speaker; its address needs not come from a search.
// uses-cert: stamp GOLD C43E-9F10-9C61-57C6
struct BtConnectOrder {
    /// The speaker.
    BtMac mac;
    /// Longest time the whole connection may take.
    core::Delay<core::ms> budget;
};

/// Drop the connection.
// uses-cert: stamp GOLD DBA1-D88E-18C8-7AA8
struct BtDisconnectOrder {};

/// Remove the pairing of a speaker from the module.
// uses-cert: stamp GOLD 8A3A-1B7D-541B-5328
struct BtForgetOrder {
    /// The speaker.
    BtMac mac;
};

/// An order for the module.
using BtOrder = std::variant<BtScanOrder, BtConnectOrder,
                             BtDisconnectOrder, BtForgetOrder>;

/// The speaker the radio keeps to go back to.
// uses-cert: stamp GOLD D8D3-C39A-D7BC-9401
struct BtSavedSpeaker {
    /// Its address.
    BtMac mac;
    /// Its name, possibly empty.
    std::string name;
};

/// Why an order was not carried out.
enum class BtJobFailure {
    /// The analog supply is off.
    AnalogOff,
    /// The module is not ready.
    NotReady,
    /// Another order of the user is being carried out.
    Busy,
    /// The module said ERROR, or did not do what was asked.
    Refused,
    /// The module did not answer.
    NoAnswer,
    /// The time of the order passed.
    TimedOut,
    /// The order was taken back.
    Aborted,
};

/// How an order ended: the list is filled by a search only.
using BtJobReport = std::expected<BtScanList, BtJobFailure>;

}  // namespace bt1058
