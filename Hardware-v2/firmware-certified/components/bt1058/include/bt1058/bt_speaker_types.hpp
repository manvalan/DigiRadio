// uses-cert: stamp-file GOLD C16A-1834-12F7-AAC1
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
// uses-cert: stamp GOLD 54B0-C448-F106-EE3C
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
// uses-cert: stamp GOLD BAED-4DF2-9215-DF2B
struct BtScanOrder {
    /// How long the module listens.
    core::Delay<core::s> inquiry;
};

/// Connect a speaker; its address needs not come from a search.
// uses-cert: stamp GOLD 5B17-C641-6A5C-75A0
struct BtConnectOrder {
    /// The speaker.
    BtMac mac;
    /// Longest time the whole connection may take.
    core::Delay<core::ms> budget;
};

/// Drop the connection.
// uses-cert: stamp GOLD EDB4-D61B-533D-6FF7
struct BtDisconnectOrder {};

/// Remove the pairing of a speaker from the module.
// uses-cert: stamp GOLD 0780-47D5-9937-C5E6
struct BtForgetOrder {
    /// The speaker.
    BtMac mac;
};

/// An order for the module.
using BtOrder = std::variant<BtScanOrder, BtConnectOrder,
                             BtDisconnectOrder, BtForgetOrder>;

/// The speaker the radio keeps to go back to.
// uses-cert: stamp GOLD 8A58-8AF4-47CC-4A02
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
